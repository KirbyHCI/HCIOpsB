#Requires -Version 5.1
<#
.SYNOPSIS
    Full HCIOpsB Workbench stack: sync addons, PMC HQ layer, all local HCI projects linked.

.EXAMPLE
    .\scripts\Apply-WorkbenchFullStack.ps1
    .\scripts\Apply-WorkbenchFullStack.ps1 -ClearCache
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
$resolveScript = Join-Path $PSScriptRoot 'Resolve-FactionsBRoot.ps1'
$activeProfilePath = Join-Path $repoRoot 'config\active-feature-profile.txt'
$opsGproj = Join-Path $repoRoot 'addon.gproj'

foreach ($name in @('ArmaReforgerServer', 'ArmaReforgerSteam', 'ArmaReforgerWorkbench')) {
    if (Get-Process -Name $name -ErrorAction SilentlyContinue) {
        throw "Close $name first."
    }
}

Write-Host ''
Write-Host 'HCIOpsB Workbench - full stack' -ForegroundColor Cyan
Write-Host '===============================' -ForegroundColor Cyan

& $gprojScript -Variant Full

$layerDir = Join-Path $repoRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
$workbenchLayer = Join-Path $layerDir 'default.layer.workbench-full'
$defaultLayer = Join-Path $layerDir 'default.layer'
if (-not (Test-Path -LiteralPath $workbenchLayer)) {
    throw "Missing layer template: $workbenchLayer"
}
Copy-Item -LiteralPath $workbenchLayer -Destination $defaultLayer -Force
Write-Host '  default.layer <- workbench-full (PMC HQ, amenities ON, WorldSim poll OFF)' -ForegroundColor Green

if ($ClearCache) {
    foreach ($profileDir in @(
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile')
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\profile')
    )) {
        foreach ($name in @('resourceDatabase.rdb', 'resourceDatabase.rdb.backup')) {
            $cachePath = Join-Path $profileDir $name
            if (Test-Path -LiteralPath $cachePath) {
                Remove-Item -LiteralPath $cachePath -Force -ErrorAction SilentlyContinue
            }
        }
    }
}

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

$profileDir = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile'
if (Test-Path -LiteralPath $profileDir) {
    $opsPath = ($opsGproj -replace '\\', '/')
    $content = @"
WBProjectList {
 Projects {
  WBProjectListItem {
   FilePath "$opsPath"
  }
 }
}
"@
    foreach ($listFile in @(Get-ChildItem -LiteralPath $profileDir -Filter '.projectList_*.conf' -File -ErrorAction SilentlyContinue)) {
        Set-Content -LiteralPath $listFile.FullName -Value $content -Encoding utf8 -NoNewline
        Write-Host "  Workbench project list: $($listFile.Name) -> HCIOpsB only" -ForegroundColor DarkGray
    }
}

if ($ClearCache) {
    $tempRoot = Join-Path $env:LOCALAPPDATA 'Temp\Arma Reforger Workbench\Projects'
    if (Test-Path -LiteralPath $tempRoot) {
        foreach ($name in @('HCIOpsB', 'HCIFactionsB', 'HCIPatches', 'hci-factionsb', 'hci-patches')) {
            $projectDir = Join-Path $tempRoot $name
            if (Test-Path -LiteralPath $projectDir) {
                Remove-Item -LiteralPath $projectDir -Recurse -Force -ErrorAction SilentlyContinue
            }
        }
    }
    foreach ($dir in @(
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile')
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\profile')
    )) {
        foreach ($name in @('resourceDatabase.rdb', 'resourceDatabase.rdb.backup')) {
            $cachePath = Join-Path $dir $name
            if (Test-Path -LiteralPath $cachePath) {
                Remove-Item -LiteralPath $cachePath -Force -ErrorAction SilentlyContinue
            }
        }
    }
    Write-Host '  Workbench resource cache cleared.' -ForegroundColor Green
}

Set-Content -LiteralPath $activeProfilePath -Value 'FULL' -Encoding utf8 -NoNewline

Write-Host ''
Write-Host 'Full stack ready for Workbench.' -ForegroundColor Green
Write-Host '  addon.gproj     full (HCIFactionsB + HCIPatches deps)' -ForegroundColor DarkGray
Write-Host '  default.layer   workbench-full (PMC HQ, no WorldSim poll on F5)' -ForegroundColor DarkGray
Write-Host '  local junctions HCIOpsB + HCIFactionsB + HCIPatches' -ForegroundColor DarkGray
Write-Host '  mod allowlist   presets/mods.hci-opsb.txt (~57 mods)' -ForegroundColor DarkGray
Write-Host '  feature mode    FULL (exited F00 baseline)' -ForegroundColor DarkGray
Write-Host ''
Write-Host 'Workbench steps:' -ForegroundColor Cyan
Write-Host '  1. Close Workbench completely, reopen Arma Reforger Tools' -ForegroundColor DarkGray
Write-Host '  2. Open HCIOpsB project (single solution entry)' -ForegroundColor DarkGray
Write-Host '  3. F7 HCIPatches / HCIFactionsB / HCIOpsB after editing those addons' -ForegroundColor DarkGray
Write-Host '  4. Open Worlds/MP/HOB_WorthyIslands.ent -> F5 -> J -> deploy PMC' -ForegroundColor DarkGray
Write-Host '  If prompted to save default.layer -> NO' -ForegroundColor DarkGray
Write-Host ''
Write-Host 'Dedicated playtest (WorldSim + playtest-local layer):' -ForegroundColor Cyan
Write-Host '  .\scripts\Start-HCIOpsBPlaytest.ps1 -Local' -ForegroundColor DarkGray
Write-Host '  (do NOT use playtest-local layer for Workbench F5 — it polls 127.0.0.1:8795)' -ForegroundColor DarkGray
