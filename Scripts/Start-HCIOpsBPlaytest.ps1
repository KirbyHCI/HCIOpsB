#Requires -Version 5.1
<#
.SYNOPSIS
  Start HCIOpsB dedicated server — default mission dev loop (-Local + LOCAL_AMENITIES).

.EXAMPLE
  .\scripts\Start-HCIOpsBPlaytest.ps1
  .\scripts\Start-HCIOpsBPlaytest.ps1 -Local
  .\scripts\Start-HCIOpsBPlaytest.ps1 -JoinDebug
  .\scripts\Start-HCIOpsBPlaytest.ps1 -AutoJoin
#>
[CmdletBinding()]
param(
    [switch]$Local,
    [switch]$Vps,
    [switch]$JoinDebug,
    [switch]$NoWorldSim,
    [switch]$WorldSim,
    [switch]$AutoJoin,
    [string]$ServerPath,
    [ValidateSet('', 'Civ', 'Cop', 'GRS', 'ION')]
    [string]$SpawnAs = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

Assert-HCIPlaytestAppsClosed

# Default: mission dev (-Local LOCAL_AMENITIES) unless -JoinDebug / -NoWorldSim
if (-not $JoinDebug -and -not $NoWorldSim -and -not ($Local -or $WorldSim -or $Vps)) {
    $Local = $true
}

if ($Local -and -not $NoWorldSim) {
    $WorldSim = $true
}

if ($JoinDebug) {
    Write-Host ''
    Write-Host 'HCI Ops playtest — JoinDebug (GM only, no RuntimeGameModeServices)' -ForegroundColor Cyan
    Write-Host ''
    $startArgs = @{ LayerSetup = ${function:Ensure-HCIOpsBDedicatedPlaytestLayer} }
    if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
    Start-HCIOpsBDedicatedServer @startArgs | Out-Null
}
elseif ($NoWorldSim) {
    Write-Host ''
    Write-Host 'HCI Ops playtest — local HQ, STANDALONE WorldSim, GM deploy (J)' -ForegroundColor Cyan
    Write-Host ''
    $startArgs = @{ LayerSetup = ${function:Ensure-HCIOpsBLocalNoSimLayer} }
    if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
    Start-HCIOpsBDedicatedServer @startArgs | Out-Null
}
else {
    if ($Local) {
        Ensure-LocalWorldSimApi | Out-Null
        $mode = 'LOCAL'
    }
    else {
        $mode = if ($Vps) { 'VPS' } else { 'STANDALONE' }
    }

    Write-Host ''
    Write-Host 'HCI Ops playtest — mission dev (WorldSim + amenities after join stable)' -ForegroundColor Cyan
    if ($mode -eq 'LOCAL') {
        Write-Host 'Integration: LOCAL_AMENITIES (127.0.0.1:8795, crates+fleet, state poll only)' -ForegroundColor DarkGray
    }
    else {
        Write-Host "Integration: $mode (RuntimeGameModeServices ~10s after first connect)" -ForegroundColor DarkGray
    }
    if ($SpawnAs) {
        Write-Host "Direct spawn: $SpawnAs (mission + WorldSim; no auto-GM)" -ForegroundColor DarkGray
    }
    Write-Host ''
    $startArgs = @{ LayerSetup = { Ensure-HCIOpsBPlaytestLayer -IntegrationMode $mode -SpawnAs $SpawnAs } }
    if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
    Start-HCIOpsBDedicatedServer @startArgs | Out-Null
}

Write-Host ''
Write-Host 'Next:  .\scripts\Join-HCIOpsBPlaytest.ps1' -ForegroundColor Cyan
if ($SpawnAs) {
    Write-Host "In-game: select/create character in join dialog, then spawn as $SpawnAs at PMC base" -ForegroundColor Cyan
}
else {
    Write-Host 'In-game: Game Master = J (deploy PMC soldier manually)' -ForegroundColor Cyan
}
Write-Host ''
Write-Host 'Log success lines:' -ForegroundColor DarkGray
Write-Host '  Player connected + client GAME (join)' -ForegroundColor DarkGray
Write-Host '  [HOB] PlaytestHostGm: GAME_MASTER granted' -ForegroundColor DarkGray
Write-Host '  [HOB] RuntimeGameModeServices: spawned deferred' -ForegroundColor DarkGray
Write-Host '  [HOB] BaseCrates: anchor from PMC spawn' -ForegroundColor DarkGray
Write-Host '  [HOB] VehicleRespawn: fleet enabled' -ForegroundColor DarkGray
if ($WorldSim -and $Local) {
    Write-Host '  [HOB] Bootstrap: ... state_poll=1 url=http://127.0.0.1:8795' -ForegroundColor DarkGray
}
Write-Host '  [HOB] DeferredAmbient: enabled ... AC managers' -ForegroundColor DarkGray

if ($AutoJoin) {
    Start-Sleep -Seconds 8
    & (Join-Path $ScriptRoot 'Join-HCIOpsBPlaytest.ps1')
}
