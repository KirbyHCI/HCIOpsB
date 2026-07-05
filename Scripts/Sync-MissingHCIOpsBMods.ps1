#Requires -Version 5.1
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'HCIOpsBPlaytestCommon.ps1')

$missingIds = @('6254D456F56BD7D1', '5D0551624969C92E')
$allIds = Get-HCIOpsBPlaytestLaunchModIds

Write-Host 'Downloading missing HCIOpsB workshop mods...' -ForegroundColor Cyan
Write-Host "  Target: $(Get-HCIPrimaryAddonsDir)" -ForegroundColor DarkGray
Write-Host "  Missing: $($missingIds -join ', ')" -ForegroundColor DarkGray

$stillMissing = Invoke-HCIPlaytestClientWorkshopDownload `
    -ModIds $allIds `
    -ModsListPath (Get-HCIOpsBPlaytestModsListPath) `
    -OpenMissingWorkshopUrls `
    -TimeoutMinutes 12

if ($stillMissing.Count -gt 0) {
    Write-Host ''
    Write-Host "Still missing after download pass: $($stillMissing -join ', ')" -ForegroundColor Red
    exit 1
}

Write-Host ''
Write-Host 'Re-running Setup-Workbench verification...' -ForegroundColor Cyan
& (Join-Path $PSScriptRoot 'Setup-Workbench.ps1') -SkipPurge
