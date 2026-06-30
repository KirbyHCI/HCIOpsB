#Requires -Version 5.1
<#
.SYNOPSIS
  Start HCI Ops WorldSim on Worthy Islands — full RuntimeGameModeServices + GM.

.EXAMPLE
  .\scripts\Start-HCIOpsBWorldSim.ps1
  .\scripts\Start-HCIOpsBWorldSim.ps1 -Standalone
  .\scripts\Start-HCIOpsBWorldSim.ps1 -AutoJoin
#>
[CmdletBinding()]
param(
    [switch]$Standalone,
    [switch]$AutoJoin,
    [string]$ServerPath
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

Assert-HCIPlaytestAppsClosed

$mode = if ($Standalone) { 'STANDALONE' } else { 'VPS' }

Write-Host ''
Write-Host 'HCI Ops WorldSim — dedicated server' -ForegroundColor Cyan
Write-Host '===================================' -ForegroundColor Cyan
Write-Host "Integration: $mode" -ForegroundColor DarkGray
Write-Host 'RuntimeGameModeServices spawns ~1.5s after GAME.' -ForegroundColor DarkGray
Write-Host ''

Ensure-HCIOpsBWorldSimLayer -IntegrationMode $mode

$startArgs = @{
    LayerSetup = { Write-Host '  default.layer already set (WorldSim)' -ForegroundColor DarkGray }
}
if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
Start-HCIOpsBDedicatedServer @startArgs | Out-Null

Write-Host ''
Write-Host 'Next:  .\scripts\Join-HCIOpsBPlaytest.ps1' -ForegroundColor Cyan
Write-Host 'In-game: Game Master = J' -ForegroundColor Cyan
Write-Host ''
Write-Host 'Log success lines:' -ForegroundColor DarkGray
Write-Host '  [HOB] WorldSimGameMode: active' -ForegroundColor DarkGray
Write-Host '  [HOB] RuntimeGameModeServices: present on layer' -ForegroundColor DarkGray
if ($mode -eq 'VPS') {
    Write-Host '  [HOB] Bootstrap: VPS worldsim client started' -ForegroundColor DarkGray
}

if ($AutoJoin) {
    Start-Sleep -Seconds 10
    & (Join-Path $ScriptRoot 'Join-HCIOpsBPlaytest.ps1')
}
