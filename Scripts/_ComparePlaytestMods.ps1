#Requires -Version 5.1
. (Join-Path $PSScriptRoot 'HCIOpsBPlaytestCommon.ps1')

$launch = @(Get-HCIOpsBPlaytestLaunchModIds)
$runtime = @(Get-HCIOpsBPlaytestRuntimeLaunchModIds)
$exclude = @((Get-HCIPlaytestAmbientQuarantineModIds) + (Get-HCIOpsBPlaytestJoinHangExcludeModIds)) | Select-Object -Unique

Write-Host "Preset launch count: $($launch.Count)"
Write-Host "Runtime -addons count: $($runtime.Count)"
Write-Host "Runtime excludes: $($exclude -join ', ')"
Write-Host ""

function Get-LogGuids {
    param([string]$Path)
    $guids = [ordered]@{}
    foreach ($line in Get-Content -LiteralPath $Path) {
        if ($line -match "guid: '([0-9A-F]{16})'") {
            $guids[$Matches[1]] = $true
        }
    }
    return @($guids.Keys)
}

$serverLog = 'C:\Users\Kirby\Documents\My Games\ArmaReforgerServer-HCIOpsB\logs\logs_2026-06-30_10-01-35\console.log'
$clientLog = 'C:\Users\Kirby\Documents\My Games\ArmaReforger\logs\logs_2026-06-30_10-02-07\console.log'

if ((Test-Path $serverLog) -and (Test-Path $clientLog)) {
    $srv = Get-LogGuids $serverLog
    $cli = Get-LogGuids $clientLog
    Write-Host "Server log Available addons guids: $($srv.Count)"
    Write-Host "Client log Available addons guids: $($cli.Count)"
    $onlySrv = $srv | Where-Object { $cli -notcontains $_ }
    $onlyCli = $cli | Where-Object { $srv -notcontains $_ }
    if ($onlySrv.Count -eq 0 -and $onlyCli.Count -eq 0) {
        Write-Host 'Available addons folder scan: IDENTICAL guids' -ForegroundColor Green
    } else {
        Write-Host "Only server: $($onlySrv -join ', ')"
        Write-Host "Only client: $($onlyCli -join ', ')"
    }
    Write-Host ''
}

# runtime vs preset
$missingFromRuntime = $launch | Where-Object { $runtime -notcontains $_ }
Write-Host 'Not in runtime -addons (quarantined/excluded):'
$missingFromRuntime | ForEach-Object { Write-Host "  $_" }

# Check runtime IDs all have folders
$addonsDir = (Get-HCIServerAddonsDir)
$missingFolders = @()
foreach ($id in $runtime) {
    $found = Get-ChildItem -LiteralPath $addonsDir -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match $id }
    if (-not $found) { $missingFolders += $id }
}
Write-Host ''
if ($missingFolders.Count -eq 0) {
    Write-Host 'All runtime mod IDs have folders under server addons dir.' -ForegroundColor Green
} else {
    Write-Host "Missing folders: $($missingFolders -join ', ')" -ForegroundColor Red
}

# gproj transitive deps not in -addons
Write-Host ''
Write-Host 'Note: -addons list is identical for server and client (same function).'
Write-Host 'addonsDir is identical: ' (Get-HCIPlaytestHostJoinPaths).AddonsDir
