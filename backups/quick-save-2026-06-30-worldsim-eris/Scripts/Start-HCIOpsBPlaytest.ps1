#Requires -Version 5.1
<#
.SYNOPSIS
  Start HCIOpsB dedicated server (defaults to WorldSim layer).

.EXAMPLE
  .\scripts\Start-HCIOpsBPlaytest.ps1
  .\scripts\Start-HCIOpsBPlaytest.ps1 -JoinDebug
  .\scripts\Start-HCIOpsBPlaytest.ps1 -AutoJoin
#>
[CmdletBinding()]
param(
    [switch]$JoinDebug,
    [switch]$Standalone,
    [switch]$AutoJoin,
    [string]$ServerPath
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }

if ($JoinDebug) {
    . (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')
    Assert-HCIPlaytestAppsClosed
    Write-Host ''
    Write-Host 'HCI Ops join-debug (no WorldSim services)' -ForegroundColor Yellow
    Write-Host ''
    $startArgs = @{ LayerSetup = ${function:Ensure-HCIOpsBDedicatedPlaytestLayer} }
    if ($ServerPath) { $startArgs['ServerPath'] = $ServerPath }
    Start-HCIOpsBDedicatedServer @startArgs | Out-Null
    Write-Host ''
    Write-Host 'Next:  .\scripts\Join-HCIOpsBPlaytest.ps1' -ForegroundColor Cyan
    if ($AutoJoin) {
        Start-Sleep -Seconds 8
        & (Join-Path $ScriptRoot 'Join-HCIOpsBPlaytest.ps1')
    }
    return
}

$worldSimArgs = @{}
if ($Standalone) { $worldSimArgs['Standalone'] = $true }
if ($AutoJoin) { $worldSimArgs['AutoJoin'] = $true }
if ($ServerPath) { $worldSimArgs['ServerPath'] = $ServerPath }
& (Join-Path $ScriptRoot 'Start-HCIOpsBWorldSim.ps1') @worldSimArgs
