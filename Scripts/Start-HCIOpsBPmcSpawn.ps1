#Requires -Version 5.1
<#
.SYNOPSIS
  HCIOpsB playtest server — your PMC HQ layer, GM deploy (J). No layer overwrite / DirectSpawn injection.

.EXAMPLE
  .\scripts\Start-HCIOpsBPmcSpawn.ps1
  .\scripts\Start-HCIOpsBPmcSpawn.ps1 -Join
#>
[CmdletBinding()]
param(
    [switch]$Join,
    [int]$Port = 2001
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

Assert-HCIPlaytestAppsClosed
Start-HCIOpsBPmcSpawnServer -BindPort $Port

if ($Join) {
    Start-Sleep -Seconds 10
    & (Join-Path $ScriptRoot 'Join-HCIOpsBPmcSpawn.ps1') -Port $Port
}
