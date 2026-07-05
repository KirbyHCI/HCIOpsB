#Requires -Version 5.1
<#
.SYNOPSIS
    HCIOpsB vanilla core — Workbench F5 or dedicated server without HCIFactionsB.

.EXAMPLE
    .\scripts\Start-HCIOpsBVanillaCore.ps1 -F5
    .\scripts\Start-HCIOpsBVanillaCore.ps1 -Join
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
    & (Join-Path $ScriptRoot 'Apply-WorkbenchVanillaCore.ps1') -F5 -ClearCache
    Write-Host ''
    Write-Host 'Mission: 29_VanillaCore.conf (no HCIFactionsB compile)' -ForegroundColor Green
    return
}

Assert-HCIOpsBAppsClosed
Start-HCIOpsBVanillaCoreServer -BindPort $Port

if ($Join) {
    $deadline = (Get-Date).AddMinutes(7)
    $ready = $false
    while ((Get-Date) -lt $deadline) {
        if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) {
            $session = Get-HCIOpsBServerSessionFromLog -ScenarioHint '29_VanillaCore'
            if ($session) {
                $tail = Get-Content (Join-Path $session.FullName 'console.log') -Tail 80 -ErrorAction SilentlyContinue
                if ($tail -match 'OnGameStateChanged = GAME') { $ready = $true; break }
            }
        }
        Start-Sleep -Seconds 3
    }
    if (-not $ready) { throw "Server never reached GAME on UDP $Port" }

    $modIds = Prepare-HCIOpsBVanillaCoreClientJoin
    Assert-HCIOpsBPlaytestModsMatchServerLog -ClientModIds $modIds -ScenarioHint '29_VanillaCore'
    $gameExe = 'E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe'
    if (-not (Test-Path $gameExe)) { throw "Client not found: $gameExe" }
    $paths = Get-HCIPlaytestHostJoinPaths
    $args = Format-ReforgerServerArgumentString (@(
        '-client', "127.0.0.1:$Port",
        '-addonsDir', $paths.AddonsDir,
        '-addons', ($modIds -join ',')
    ) + (Get-HCIPlaytestVmErrorModeArgs))
    Write-Host "Joining vanilla core ($($modIds.Count) mods) ..." -ForegroundColor Cyan
    Start-Process -FilePath $gameExe -ArgumentList $args -WorkingDirectory (Split-Path $gameExe)
}
