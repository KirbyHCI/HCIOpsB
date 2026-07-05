#Requires -Version 5.1
<#
.SYNOPSIS
  Start HCIOpsB spawn-test mission (plain game mode, vanilla CIV auto-spawn).

.EXAMPLE
  .\scripts\Start-HCIOpsBSpawnTest.ps1
  .\scripts\Start-HCIOpsBSpawnTest.ps1 -Join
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

Start-HCIOpsBSpawnTestServer -BindPort $Port

if ($Join) {
    Start-Sleep -Seconds 8
    & (Join-Path $ScriptRoot 'Join-HCIOpsBSpawnTest.ps1') -Port $Port
}
