#Requires -Version 5.1
<#
.SYNOPSIS
  Start HCIOpsB dedicated server — light boot, WorldSim activates after join stable.

.EXAMPLE
  .\scripts\Start-HCIOpsBPlaytest.ps1
  .\scripts\Start-HCIOpsBPlaytest.ps1 -Vps
  .\scripts\Start-HCIOpsBPlaytest.ps1 -JoinDebug
  .\scripts\Start-HCIOpsBPlaytest.ps1 -AutoJoin
#>
[CmdletBinding()]
param(
    [switch]$Vps,
    [switch]$JoinDebug,
    [switch]$WorldSim,
    [switch]$AutoJoin,
    [string]$ServerPath
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

Assert-HCIPlaytestAppsClosed

if ($JoinDebug -or (-not $WorldSim)) {
    Write-Host ''
    Write-Host 'HCI Ops playtest — playable (GM + PMC spawn, no WorldSim defer)' -ForegroundColor Cyan
    Write-Host ''
    $startArgs = @{ LayerSetup = ${function:Ensure-HCIOpsBDedicatedPlaytestLayer} }
    if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
    Start-HCIOpsBDedicatedServer @startArgs | Out-Null
}
else {
    $mode = if ($Vps) { 'VPS' } else { 'STANDALONE' }
    Write-Host ''
    Write-Host 'HCI Ops playtest — light boot, WorldSim after join stable' -ForegroundColor Cyan
    Write-Host "Integration: $mode (RuntimeGameModeServices ~10s after first connect)" -ForegroundColor DarkGray
    Write-Host ''
    $startArgs = @{ LayerSetup = { Ensure-HCIOpsBPlaytestLayer -IntegrationMode $mode } }
    if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
    Start-HCIOpsBDedicatedServer @startArgs | Out-Null
}

Write-Host ''
Write-Host 'Next:  .\scripts\Join-HCIOpsBPlaytest.ps1' -ForegroundColor Cyan
Write-Host 'In-game: Game Master = J' -ForegroundColor Cyan
Write-Host ''
Write-Host 'Log success lines:' -ForegroundColor DarkGray
Write-Host '  Player connected + client GAME (join)' -ForegroundColor DarkGray
Write-Host '  [HOB] WorldSim: activated after join stable' -ForegroundColor DarkGray
Write-Host '  [HOB] DeferredAmbient: enabled ... AC managers' -ForegroundColor DarkGray

if ($AutoJoin) {
    Start-Sleep -Seconds 8
    & (Join-Path $ScriptRoot 'Join-HCIOpsBPlaytest.ps1')
}
