#Requires -Version 5.1
<#
.SYNOPSIS
  Start the local HCIOpsB WorldSim FastAPI service (127.0.0.1:8795).

.EXAMPLE
  .\scripts\Start-LocalWorldSim.ps1
  .\scripts\Start-LocalWorldSim.ps1 -InstallDeps
  .\scripts\Start-LocalWorldSim.ps1 -Foreground
#>
[CmdletBinding()]
param(
    [int]$Port = 8795,
    [switch]$InstallDeps,
    [switch]$Foreground
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

Write-Host ''
Write-Host 'HCI Ops local WorldSim API' -ForegroundColor Cyan
Write-Host '==========================' -ForegroundColor Cyan
Write-Host ''

if ($Foreground) {
    $serviceRoot = Join-Path $script:HCIOpsBPlaytestRoot 'services\worldsim'
    $venvPython = Join-Path $serviceRoot '.venv\Scripts\python.exe'
    if (-not (Test-Path -LiteralPath $venvPython) -or $InstallDeps) {
        Ensure-LocalWorldSimApi -Port $Port -InstallDeps
    }
    if (Test-LocalWorldSimHealth -Port $Port) {
        Write-Host "Already running on http://127.0.0.1:$Port/health" -ForegroundColor Yellow
        return
    }
    $env:HOB_WORLDSIM_TOKEN = ''
    Write-Host "Foreground uvicorn on http://127.0.0.1:$Port (Ctrl+C to stop)" -ForegroundColor DarkGray
    Set-Location -LiteralPath $serviceRoot
    & $venvPython -m uvicorn app.main:app --host 127.0.0.1 --port $Port
    return
}

Ensure-LocalWorldSimApi -Port $Port -InstallDeps:$InstallDeps

Write-Host ''
Write-Host 'Probe:  Invoke-WebRequest http://127.0.0.1:8795/health' -ForegroundColor Cyan
Write-Host 'Next:   .\scripts\Start-HCIOpsBPlaytest.ps1 -Local' -ForegroundColor Cyan
Write-Host ''
