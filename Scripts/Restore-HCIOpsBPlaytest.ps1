#Requires -Version 5.1
<#
.SYNOPSIS
    Restore HCIOpsB to normal PMC playtest state (full gproj + playtest-local layer).

.EXAMPLE
    .\scripts\Restore-HCIOpsBPlaytest.ps1
    .\scripts\Restore-HCIOpsBPlaytest.ps1 -ClearCache
#>
[CmdletBinding()]
param(
    [switch]$ClearCache
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$layerScript = Join-Path $PSScriptRoot 'Try-WorkbenchLayer.ps1'
$setupScript = Join-Path $PSScriptRoot 'Setup-Workbench.ps1'
$gprojScript = Join-Path $PSScriptRoot 'Use-HCIOpsBAddonGproj.ps1'

foreach ($name in @('ArmaReforgerServer', 'ArmaReforgerSteam', 'ArmaReforgerWorkbench')) {
    if (Get-Process -Name $name -ErrorAction SilentlyContinue) {
        throw "Close $name first."
    }
}

Write-Host ''
Write-Host 'Restoring HCIOpsB playtest defaults ...' -ForegroundColor Cyan
Write-Host '=====================================' -ForegroundColor Cyan

& $gprojScript -Variant Full

if ($ClearCache) {
    & $layerScript playtest-local -ClearCache
}
else {
    & $layerScript playtest-local
}

Write-Host ''
Write-Host 'Re-linking full mod stack (HCIOpsB + HCIFactionsB) ...' -ForegroundColor Yellow
$setupArgs = @{
    ProjectRoot = $repoRoot
}
if ($ClearCache) { $setupArgs['ClearCache'] = $true }
& $setupScript @setupArgs

Write-Host ''
Write-Host 'HCIOpsB restored.' -ForegroundColor Green
Write-Host '  default.layer <- playtest-local (PMC HQ ~1871/2850)' -ForegroundColor DarkGray
Write-Host '  addon.gproj <- full stack (HCIFactionsB + HCIPatches deps)' -ForegroundColor DarkGray
Write-Host ''
Write-Host 'Normal playtest server:' -ForegroundColor Cyan
Write-Host '  .\scripts\Start-HCIOpsBPlaytest.ps1 -Local' -ForegroundColor DarkGray
Write-Host 'Workbench full stack (PMC HQ + all HCI addons):' -ForegroundColor Cyan
Write-Host '  .\scripts\Apply-WorkbenchFullStack.ps1 -ClearCache' -ForegroundColor DarkGray
Write-Host 'Workbench F5 bare (1250/3168 template):' -ForegroundColor Cyan
Write-Host '  .\scripts\Apply-WorkbenchF5Lite.ps1 -F5 -ClearCache' -ForegroundColor DarkGray
