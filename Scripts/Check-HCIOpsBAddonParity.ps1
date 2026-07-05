#Requires -Version 5.1
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'HCIOpsBPlaytestCommon.ps1')

$clientIds = @(Get-HCIOpsBPlaytestMatchedModIds | ForEach-Object { $_.ToUpper() } | Sort-Object)
$paths = Get-HCIPlaytestHostJoinPaths

Write-Host ''
Write-Host 'HCIOpsB addon parity check' -ForegroundColor Cyan
Write-Host '==========================' -ForegroundColor Cyan
Write-Host ''
Write-Host "Client preset count: $($clientIds.Count)"
Write-Host "addonsDir (both):    $($paths.AddonsDir)"
Write-Host ''

$logRoot = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer-HCIOpsB\logs'
$sessions = @(Get-ChildItem -LiteralPath $logRoot -Directory -Filter 'logs_*' -ErrorAction SilentlyContinue | Sort-Object Name -Descending)

if ($sessions.Count -eq 0) {
    Write-Host 'No server logs found — start server once, then re-run.' -ForegroundColor Yellow
    exit 0
}

$checked = 0
foreach ($session in $sessions | Select-Object -First 3) {
    $console = Join-Path $session.FullName 'console.log'
    if (-not (Test-Path -LiteralPath $console)) { continue }

    $line = Select-String -LiteralPath $console -Pattern '^.*CLI Params:.*-addons ' | Select-Object -Last 1
    if (-not $line) { continue }

    $m = [regex]::Match($line.Line, '-addons ([0-9A-F,]+)')
    if (-not $m.Success) { continue }

    $serverIds = @(($m.Groups[1].Value -split ',') | ForEach-Object { $_.Trim().ToUpper() } | Sort-Object)
    $checked++

    Write-Host "Session: $($session.Name)" -ForegroundColor DarkGray
    Write-Host "  Server log count: $($serverIds.Count)"

    $diff = @(Compare-Object $serverIds $clientIds)
    $onlyServer = @($diff | Where-Object SideIndicator -eq '<=')
    $onlyClient = @($diff | Where-Object SideIndicator -eq '=>')

    if ($onlyServer.Count -eq 0 -and $onlyClient.Count -eq 0 -and $serverIds.Count -eq $clientIds.Count) {
        Write-Host '  MATCH — server log equals client preset' -ForegroundColor Green
    }
    else {
        Write-Host '  MISMATCH' -ForegroundColor Red
        if ($onlyServer.Count -gt 0) {
            Write-Host "  Only on server ($($onlyServer.Count)):"
            $onlyServer.InputObject | ForEach-Object { Write-Host "    $_" }
        }
        if ($onlyClient.Count -gt 0) {
            Write-Host "  Only on client preset ($($onlyClient.Count)):"
            $onlyClient.InputObject | ForEach-Object { Write-Host "    $_" }
        }
    }
    Write-Host ''
}

if ($checked -eq 0) {
    Write-Host 'No server sessions with -addons in console.log' -ForegroundColor Yellow
}

# Folder presence on addonsDir
Write-Host 'Local project deploy folders:' -ForegroundColor DarkGray
$serverAddons = $paths.AddonsDir
$missing = @()
foreach ($modId in $clientIds) {
    $folder = Get-ChildItem -LiteralPath $serverAddons -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match $modId }
    if (-not $folder) { $missing += $modId }
}
if ($missing.Count -eq 0) {
    Write-Host "  All $($clientIds.Count) mod folders present under addonsDir" -ForegroundColor Green
}
else {
    Write-Host "  Missing $($missing.Count) mod folder(s) on disk:" -ForegroundColor Red
    $missing | ForEach-Object { Write-Host "    $_" }
}

Write-Host ''
$hcio = $clientIds | Where-Object { $_ -eq '8F3C91D4A6B27E50' }
$hfac = $clientIds | Where-Object { $_ -eq '9A7C4D1F3B5F6208' }
Write-Host "HCIOpsB in list:  $(if ($hcio) { 'yes' } else { 'NO' })"
Write-Host "HCIFactionsB in list: $(if ($hfac) { 'yes' } else { 'NO' })"
Write-Host ''

Write-Host 'Client search path junctions:' -ForegroundColor DarkGray
foreach ($p in (Get-HCIPlaytestAddonJunctionLinkPaths)) {
    if (-not (Test-Path -LiteralPath $p)) {
        Write-Host "  (missing) $p"
        continue
    }
    $item = Get-Item -LiteralPath $p -Force
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        $target = ($item | Select-Object -ExpandProperty Target) -join '; '
        $ok = ($target -replace '\\$','') -eq ($paths.AddonsDir -replace '\\$','')
        $color = if ($ok) { 'Green' } else { 'Yellow' }
        Write-Host "  $p" -ForegroundColor $color
        Write-Host "    -> $target"
    }
    else {
        Write-Host "  $p (regular folder, not junctioned)" -ForegroundColor Yellow
    }
}
Write-Host ''
