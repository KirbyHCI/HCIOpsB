#Requires -Version 5.1
<#
.SYNOPSIS
  Vanilla bastard Worthy mission — gproj deps + local projects, vanilla faction stand-ins.

.EXAMPLE
  .\scripts\Start-HCIOpsBVanillaBastard.ps1 -F5
  .\scripts\Start-HCIOpsBVanillaBastard.ps1 -Join
#>
[CmdletBinding()]
param(
    [switch]$F5,
    [switch]$Join,
    [int]$Port = 2001
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
$RepoRoot = Split-Path -Parent $ScriptRoot
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

function Assert-HCIOpsBAppsClosed {
    foreach ($name in @('ArmaReforgerServer', 'ArmaReforgerSteam', 'ArmaReforgerWorkbench')) {
        if (Get-Process -Name $name -ErrorAction SilentlyContinue) {
            throw "Close $name first."
        }
    }
}

if ($F5) {
    Assert-HCIOpsBAppsClosed
    & (Join-Path $ScriptRoot 'Use-HCIOpsBAddonGproj.ps1') -Variant Full
    Use-HCIOpsBVanillaBastardLayer
    & (Join-Path $ScriptRoot 'Setup-Workbench.ps1') @(
        @{
            ProjectRoot  = $RepoRoot
            ModsListPath = (Get-HCIOpsBVanillaBastardModsListPath)
            ClearCache   = $true
        }
    )
    Write-Host ''
    Write-Host 'Workbench F5 (vanilla bastard layer):' -ForegroundColor Green
    Write-Host '  1. Reopen Workbench -> HCIOpsB + HCIFactionsB' -ForegroundColor DarkGray
    Write-Host '  2. F7 HCIFactionsB, F7 HCIOpsB' -ForegroundColor DarkGray
    Write-Host '  3. Open Worlds/MP/HOB_WorthyIslands.ent -> F5 -> J' -ForegroundColor DarkGray
    Write-Host '  Mission 28_VanillaBastard.conf | layer: vanilla-bastard' -ForegroundColor DarkGray
    Write-Host '  Server: run without -F5, then -Join' -ForegroundColor DarkGray
    Write-Host ''
    Write-Host 'Ops core without factions compile: Start-HCIOpsBVanillaCore.ps1 -F5' -ForegroundColor DarkGray
    return
}

Assert-HCIOpsBAppsClosed
Start-HCIOpsBVanillaBastardServer -BindPort $Port

if ($Join) {
    $deadline = (Get-Date).AddMinutes(7)
    $ready = $false
    while ((Get-Date) -lt $deadline) {
        if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) {
            $session = Get-HCIOpsBServerSessionFromLog -ScenarioHint '28_VanillaBastard'
            if ($session) {
                $tail = Get-Content (Join-Path $session.FullName 'console.log') -Tail 80 -ErrorAction SilentlyContinue
                if ($tail -match 'OnGameStateChanged = GAME') { $ready = $true; break }
            }
        }
        Start-Sleep -Seconds 3
    }
    if (-not $ready) { throw "Server never reached GAME on UDP $Port" }

    $modIds = Prepare-HCIOpsBVanillaBastardClientJoin
    Assert-HCIOpsBPlaytestModsMatchServerLog -ClientModIds $modIds -ScenarioHint '28_VanillaBastard'
    $gameExe = 'E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe'
    if (-not (Test-Path $gameExe)) { throw "Client not found: $gameExe" }
    $paths = Get-HCIPlaytestHostJoinPaths
    $args = Format-ReforgerServerArgumentString (@(
        '-client', "127.0.0.1:$Port",
        '-addonsDir', $paths.AddonsDir,
        '-addons', ($modIds -join ',')
    ) + (Get-HCIPlaytestVmErrorModeArgs))
    Write-Host "Joining vanilla bastard ($($modIds.Count) mods) ..." -ForegroundColor Cyan
    Start-Process -FilePath $gameExe -ArgumentList $args -WorkingDirectory (Split-Path $gameExe)
}
