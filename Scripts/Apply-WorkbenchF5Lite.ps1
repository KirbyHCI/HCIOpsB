#Requires -Version 5.1
<#
.SYNOPSIS
    Prep Workbench on HOB_WorthyIslands — purges to HCIOpsB mod allowlist every run.

.EXAMPLE
    .\scripts\Apply-WorkbenchF5Lite.ps1
    .\scripts\Apply-WorkbenchF5Lite.ps1 -F5
    .\scripts\Apply-WorkbenchF5Lite.ps1 -WorldSim
    .\scripts\Apply-WorkbenchF5Lite.ps1 -F5 -ClearCache
#>
[CmdletBinding()]
param(
    [switch]$F5,
    [switch]$WorldSim,
    [switch]$LocalHQ,
    [switch]$ClearCache
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$layerScript = Join-Path $PSScriptRoot 'Try-WorkbenchLayer.ps1'
$setupScript = Join-Path $PSScriptRoot 'Setup-Workbench.ps1'
$resolveScript = Join-Path $PSScriptRoot 'Resolve-FactionsBRoot.ps1'
$repoRoot = Split-Path -Parent $PSScriptRoot
. $resolveScript
$opsGproj = Join-Path $repoRoot 'addon.gproj'
$runtimePrefab = Join-Path $repoRoot 'Prefabs\Systems\HOB_RuntimeGameModeServices.et'
$runtimePrefabFix = "$runtimePrefab.fixed"
$layerVariant = if ($LocalHQ) { 'playtest-local' } elseif ($F5) { 'f5bare' } elseif ($WorldSim) { 'worldsim' } else { 'edit' }

function Sync-HCIOpsBWorkbenchProjects {
    $profileDir = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile'
    if (-not (Test-Path -LiteralPath $profileDir)) { return }

    $projectLists = Get-ChildItem -LiteralPath $profileDir -Filter '.projectList_*.conf' -File -ErrorAction SilentlyContinue
    if (-not $projectLists) { return }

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

    foreach ($listFile in $projectLists) {
        $existing = Get-Content -LiteralPath $listFile.FullName -Raw -ErrorAction SilentlyContinue
        if ($existing -match 'hci-factionsb/addon\.gproj' -or $existing -match [regex]::Escape('HCIMission/hci-factionsb') -or $existing -notmatch [regex]::Escape($opsPath)) {
            Set-Content -LiteralPath $listFile.FullName -Value $content -Encoding utf8 -NoNewline
            Write-Host "Fixed Workbench project list: $($listFile.Name)" -ForegroundColor Green
            Write-Host '  HCIOpsB only — HCIFactionsB loads once via addon junction (sibling folder, not nested scan).' -ForegroundColor DarkGray
        }
    }
}

function Clear-WorkbenchProjectCaches {
    $tempRoot = Join-Path $env:LOCALAPPDATA 'Temp\Arma Reforger Workbench\Projects'
    if (Test-Path -LiteralPath $tempRoot) {
        foreach ($name in @('HCIOpsB', 'HCIFactionsB', 'hci-factionsb')) {
            $projectDir = Join-Path $tempRoot $name
            if (Test-Path -LiteralPath $projectDir) {
                Remove-Item -LiteralPath $projectDir -Recurse -Force -ErrorAction SilentlyContinue
                Write-Host "Cleared Workbench temp project cache: $name" -ForegroundColor Green
            }
        }
    }

    $profileDir = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile'
    if (Test-Path -LiteralPath $profileDir) {
        Get-ChildItem -LiteralPath $profileDir -Filter 'resourceDatabase.rdb*' -File -ErrorAction SilentlyContinue |
            Remove-Item -Force -ErrorAction SilentlyContinue
    }
}

if (Test-Path -LiteralPath $runtimePrefabFix) {
    try {
        Copy-Item -LiteralPath $runtimePrefabFix -Destination $runtimePrefab -Force
        Remove-Item -LiteralPath $runtimePrefabFix -Force
        Write-Host 'Applied HOB_RuntimeGameModeServices.et (bare GenericEntity, no vanilla parent).' -ForegroundColor Green
    }
    catch {
        Write-Host 'Close Workbench to apply HOB_RuntimeGameModeServices.et fix (.fixed staged).' -ForegroundColor Yellow
    }
}

Sync-HCIOpsBWorkbenchProjects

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
$factionsRoot = Sync-HCIFactionsBWorkbenchLinks -ProjectRoot $repoRoot -AddonsDirs $extraAddons
Clear-WorkbenchProjectCaches

Write-Host ''
Write-Host 'HCIOpsB Workbench prep' -ForegroundColor Cyan
Write-Host '======================' -ForegroundColor Cyan

if ($ClearCache) {
    & $layerScript $layerVariant -ClearCache
}
else {
    & $layerScript $layerVariant
}

Write-Host ''
Write-Host 'Enforcing HCIOpsB mod allowlist (purge extras from addon store) ...' -ForegroundColor Yellow
$setupArgs = @('-ProjectRoot', $repoRoot)
if ($ClearCache) { $setupArgs += '-ClearCache' }
& $setupScript @setupArgs

Write-Host ''
Write-Host 'Close Workbench completely, then reopen.' -ForegroundColor Yellow
Write-Host 'After reopening Workbench:' -ForegroundColor Yellow
Write-Host '  1. Solution should show HCIOpsB only (NOT HCIMission/hci-factionsb as a second project)' -ForegroundColor DarkGray
Write-Host '  2. F7 HCIOpsB (F7 HCIFactionsB only when you changed factions scripts)' -ForegroundColor DarkGray
Write-Host '  3. Open Worlds/MP/HOB_WorthyIslands.ent — skip opening mission conf first' -ForegroundColor DarkGray
if ($LocalHQ) {
    Write-Host '  4. Layer is playtest-local — your PMC HQ @ ~1871/2850' -ForegroundColor DarkGray
    Write-Host '  5. F5 -> wait for auto-GM -> press J -> deploy HFB_PMC at spawn point' -ForegroundColor DarkGray
}
elseif ($F5) {
    Write-Host '  4. Layer is f5bare — F5 -> press J for Game Master' -ForegroundColor DarkGray
}
elseif ($WorldSim) {
    Write-Host '  4. Layer is worldsim — GameMode + RuntimeGameModeServices on layer' -ForegroundColor DarkGray
}
else {
    Write-Host '  4. Layer is edit (terrain only) — world should become interactive after ~12s load' -ForegroundColor DarkGray
    Write-Host '  5. Before F5: re-run with -F5, close/reopen world, then F5' -ForegroundColor DarkGray
}
Write-Host ''
Write-Host 'Log should list ~75 addon dirs, not 100+. Extra mods = re-run this script with Workbench closed.' -ForegroundColor DarkGray
Write-Host 'If editor asks to save default.layer after reopen -> NO (discard cached fat layer).' -ForegroundColor DarkGray
