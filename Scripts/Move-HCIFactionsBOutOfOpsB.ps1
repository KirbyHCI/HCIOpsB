#Requires -Version 5.1
<#
.SYNOPSIS
    Move HCIFactionsB out of HCIOpsB tree so Workbench mounts it once (not $HCIOpsB:hci-factionsb + $HCIFactionsB).

.EXAMPLE
    .\scripts\Move-HCIFactionsBOutOfOpsB.ps1
    .\scripts\Move-HCIFactionsBOutOfOpsB.ps1 -Force
#>
[CmdletBinding()]
param(
    [switch]$Force
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$ProjectRoot = Split-Path -Parent $ScriptRoot
. (Join-Path $ScriptRoot 'Resolve-FactionsBRoot.ps1')

$legacyNested = Join-Path $ProjectRoot 'hci-factionsb'
$dest = Join-Path (Split-Path -Parent $ProjectRoot) 'HCIOpsB-factionsb'
$configPath = Join-Path $ProjectRoot 'config\factionsb-root.path'

$proc = Get-Process -Name 'ArmaReforgerWorkbench' -ErrorAction SilentlyContinue
if ($proc -and -not $Force) {
    throw 'Close Arma Reforger Workbench before moving HCIFactionsB (or pass -Force).'
}

if (-not (Test-Path -LiteralPath $legacyNested)) {
    if (Test-Path -LiteralPath $dest) {
        Write-Host "HCIFactionsB already external: $dest" -ForegroundColor Green
    }
    else {
        throw "Neither nested nor sibling HCIFactionsB found. Expected: $legacyNested or $dest"
    }
}
else {
    if (Test-Path -LiteralPath $dest) {
        throw "Destination already exists: $dest`nRemove or merge manually, then re-run."
    }

    Write-Host "Moving HCIFactionsB out of HCIOpsB scan tree ..." -ForegroundColor Cyan
    Write-Host "  From: $legacyNested" -ForegroundColor DarkGray
    Write-Host "  To:   $dest" -ForegroundColor DarkGray
    Move-Item -LiteralPath $legacyNested -Destination $dest
    Write-Host 'Move complete.' -ForegroundColor Green
}

$configDir = Split-Path -Parent $configPath
if (-not (Test-Path -LiteralPath $configDir)) {
    New-Item -ItemType Directory -Path $configDir -Force | Out-Null
}
Set-Content -LiteralPath $configPath -Value '../HCIOpsB-factionsb' -Encoding utf8 -NoNewline

$modsPaths = Join-Path $ScriptRoot 'mods.paths.json'
$extraAddons = @()
if (Test-Path -LiteralPath $modsPaths) {
    $json = Get-Content -LiteralPath $modsPaths -Raw | ConvertFrom-Json
    foreach ($prop in @('gameAddonsDir', 'workbenchAddonsDir')) {
        $val = $json.$prop
        if ($val) { $extraAddons += $val }
    }
}

$factionsRoot = Sync-HCIFactionsBWorkbenchLinks -ProjectRoot $ProjectRoot -AddonsDirs $extraAddons
Write-Host "HCIFactionsB root: $factionsRoot" -ForegroundColor Cyan

& (Join-Path $ScriptRoot 'Relink-HCIFactionsBJunctions.ps1')

Write-Host ''
Write-Host 'Run Workbench prep + cache purge:' -ForegroundColor Yellow
Write-Host '  .\scripts\Apply-WorkbenchF5Lite.ps1 -ClearCache' -ForegroundColor DarkGray
Write-Host ''
Write-Host 'Next: close Workbench, reopen HCIOpsB only, F7 HCIOpsB, open HOB_WorthyIslands.ent' -ForegroundColor Yellow
Write-Host 'Log should show ONE HCIFactionsB scan (no $HCIOpsB:hci-factionsb paths).' -ForegroundColor DarkGray
