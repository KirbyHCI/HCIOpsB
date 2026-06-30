#Requires -Version 5.1
<#
.SYNOPSIS
  Start HCI Ops WorldSim on Worthy Islands — full RuntimeGameModeServices + GM.

.EXAMPLE
  .\scripts\Start-HCIOpsBWorldSim.ps1 -Local
  .\scripts\Start-HCIOpsBWorldSim.ps1 -Standalone
  .\scripts\Start-HCIOpsBWorldSim.ps1 -Vps
  .\scripts\Start-HCIOpsBWorldSim.ps1 -AutoJoin
#>
[CmdletBinding()]
param(
    [switch]$Local,
    [switch]$Standalone,
    [switch]$Vps,
    [switch]$AutoJoin,
    [string]$ServerPath
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

Assert-HCIPlaytestAppsClosed

if ($Local) {
    Ensure-LocalWorldSimApi | Out-Null
    $mode = 'LOCAL'
}
elseif ($Standalone) {
    $mode = 'STANDALONE'
}
elseif ($Vps) {
    $mode = 'VPS'
}
else {
    $mode = 'LOCAL'
}

Write-Host ''
Write-Host 'HCI Ops WorldSim — dedicated server' -ForegroundColor Cyan
Write-Host '===================================' -ForegroundColor Cyan
if ($mode -eq 'LOCAL') {
    Write-Host 'Integration: LOCAL (127.0.0.1:8795, read-only polls)' -ForegroundColor DarkGray
}
else {
    Write-Host "Integration: $mode (light boot, services after join)" -ForegroundColor DarkGray
}
Write-Host 'RuntimeGameModeServices spawns ~10s after first player connect.' -ForegroundColor DarkGray
Write-Host ''

Ensure-HCIOpsBPlaytestLayer -IntegrationMode $mode

$startArgs = @{
    LayerSetup = { Write-Host '  default.layer already set (deferred WorldSim)' -ForegroundColor DarkGray }
}
if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
Start-HCIOpsBDedicatedServer @startArgs | Out-Null

Write-Host ''
Write-Host 'Next:  .\scripts\Join-HCIOpsBPlaytest.ps1' -ForegroundColor Cyan
Write-Host 'In-game: Game Master = J' -ForegroundColor Cyan
Write-Host ''
Write-Host 'Log success lines:' -ForegroundColor DarkGray
Write-Host '  [HOB] WorldSim: activated after join stable' -ForegroundColor DarkGray
Write-Host '  [HOB] RuntimeGameModeServices: spawned deferred' -ForegroundColor DarkGray
if ($mode -eq 'LOCAL') {
    Write-Host '  [HOB] Bootstrap: VPS worldsim client started ... state_poll=1' -ForegroundColor DarkGray
}
elseif ($mode -eq 'VPS') {
    Write-Host '  [HOB] Bootstrap: VPS worldsim client started' -ForegroundColor DarkGray
}

if ($AutoJoin) {
    Start-Sleep -Seconds 10
    & (Join-Path $ScriptRoot 'Join-HCIOpsBPlaytest.ps1')
}
