#Requires -Version 5.1
<#
.SYNOPSIS
    Workbench prep for HCIOpsB mission core without HCIFactionsB compile.

.EXAMPLE
    .\scripts\Apply-WorkbenchVanillaCore.ps1 -F5
    .\scripts\Apply-WorkbenchVanillaCore.ps1 -F5 -ClearCache
#>
[CmdletBinding()]
param(
    [switch]$F5,
    [switch]$ClearCache
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$layerScript = Join-Path $PSScriptRoot 'Try-WorkbenchLayer.ps1'
$setupScript = Join-Path $PSScriptRoot 'Setup-Workbench.ps1'
$gprojScript = Join-Path $PSScriptRoot 'Use-HCIOpsBAddonGproj.ps1'
$repoRoot = Split-Path -Parent $PSScriptRoot
$layerVariant = if ($F5) { 'vanilla-core' } else { 'edit' }

foreach ($name in @('ArmaReforgerServer', 'ArmaReforgerSteam', 'ArmaReforgerWorkbench')) {
    if (Get-Process -Name $name -ErrorAction SilentlyContinue) {
        throw "Close $name first."
    }
}

& $gprojScript -Variant VanillaCore

if ($ClearCache) {
    & $layerScript $layerVariant -ClearCache
}
else {
    & $layerScript $layerVariant
}

Write-Host ''
Write-Host 'Purging addon store to vanilla-core allowlist (HCIOpsB only, no HCIFactionsB) ...' -ForegroundColor Yellow
$setupArgs = @{
    ProjectRoot  = $repoRoot
    ModsListPath = (Join-Path $repoRoot 'presets\mods.hci-opsb-vanilla-core.txt')
    VanillaCore  = $true
}
if ($ClearCache) { $setupArgs['ClearCache'] = $true }
& $setupScript @setupArgs

Write-Host ''
Write-Host 'Vanilla core Workbench prep complete.' -ForegroundColor Cyan
Write-Host '  1. Close Workbench completely, reopen HCIOpsB project ONLY' -ForegroundColor DarkGray
Write-Host '  2. F7 HCIOpsB (do NOT F7 HCIFactionsB — it is not in this stack)' -ForegroundColor DarkGray
Write-Host '  3. Open Worlds/MP/HOB_WorthyIslands.ent -> F5 -> J for GM' -ForegroundColor DarkGray
Write-Host '  4. Spawn as FIA at default spawn (1250/3168 area)' -ForegroundColor DarkGray
Write-Host ''
Write-Host 'Restore normal PMC playtest: .\scripts\Restore-HCIOpsBPlaytest.ps1' -ForegroundColor Yellow
