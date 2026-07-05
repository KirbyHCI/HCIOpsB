#Requires -Version 5.1
<#
.SYNOPSIS
  Mirror the EXACT server addons folder to all client paths (robocopy /MIR).

.EXAMPLE
  .\scripts\Mirror-ServerAddonsToClient.ps1
#>
[CmdletBinding()]
param(
    [string]$SourceAddonsDir = ''
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIPlaytestCommon.ps1')

if (-not $SourceAddonsDir) {
    $SourceAddonsDir = Get-HCIServerAddonsDir
}

Mirror-HCIPlaytestServerAddonsToClient -SourceAddonsDir $SourceAddonsDir
