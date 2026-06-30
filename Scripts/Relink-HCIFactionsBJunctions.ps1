#Requires -Version 5.1
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'Resolve-FactionsBRoot.ps1')
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$target = Get-HCIFactionsBRoot -ProjectRoot $ProjectRoot
Write-Host "HCIFactionsB target: $target" -ForegroundColor Cyan

$modsPaths = Join-Path $PSScriptRoot 'mods.paths.json'
$dirs = @(
    (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\addons')
)
if (Test-Path -LiteralPath $modsPaths) {
    $json = Get-Content -LiteralPath $modsPaths -Raw | ConvertFrom-Json
    foreach ($prop in @('gameAddonsDir', 'workbenchAddonsDir')) {
        if ($json.$prop) { $dirs += $json.$prop }
    }
}

foreach ($addonsDir in ($dirs | Select-Object -Unique)) {
    if (-not (Test-Path -LiteralPath $addonsDir)) { continue }
    $link = Join-Path $addonsDir 'HCIFactionsB_9A7C4D1F3B5F6208'
    if (Test-Path -LiteralPath $link) {
        Remove-Item -LiteralPath $link -Force -Recurse
        Write-Host "Removed stale link: $link" -ForegroundColor Yellow
    }
    Ensure-ProjectJunctionLink -LinkPath $link -TargetPath $target -Title 'HCIFactionsB' | Out-Null
    Write-Host "Linked: $link -> $target" -ForegroundColor Green
}
