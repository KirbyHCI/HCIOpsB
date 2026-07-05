#Requires -Version 5.1
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'HCIPlaytestCommon.ps1')

$modId = '6254D456F56BD7D1'
$deps = @('595F2BF2F44836FB', '1337C0DE5DABBEEF', 'BADC0DEDABBEDA5E')
Enable-HCIWorkshopModEntries -ModIds @($modId)
Start-Process "https://reforger.armaplatform.com/workshop/$modId"

$gameExe = Get-HCIReforgerClientExePath
if (-not $gameExe) { throw 'Arma Reforger client not found' }

$launchIds = (@($modId) + $deps) -join ','
$argumentList = Format-ReforgerServerArgumentString @(
    '-addonDownloadDir', 'E:\ReforgerAddons'
    '-addonsDir', 'E:\ReforgerAddons\addons'
    '-addons', $launchIds
)

Write-Host "Launching Reforger for Tactical Patches Pack..."
Write-Host "  $argumentList"
Start-Process -FilePath $gameExe -ArgumentList $argumentList -WorkingDirectory (Split-Path -Parent $gameExe)

$deadline = (Get-Date).AddMinutes(8)
while ((Get-Date) -lt $deadline) {
    Start-Sleep -Seconds 15
    $hit = Find-HCIPlaytestModFolder -ModId $modId -Root (Get-HCIPrimaryAddonsDir)
    if ($hit -and (Test-Path (Join-Path $hit.FullName 'ServerData.json'))) {
        Write-Host 'Tactical Patches Pack downloaded.' -ForegroundColor Green
        exit 0
    }
    Write-Host "  waiting... $(Get-Date -Format 'HH:mm:ss')"
}

Write-Host 'Timed out — subscribe on the workshop page if prompted, then re-run Setup-Workbench.ps1 -DownloadMissing' -ForegroundColor Yellow
exit 1
