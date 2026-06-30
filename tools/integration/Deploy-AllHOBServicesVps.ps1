#Requires -Version 5.1
<#
.SYNOPSIS
  Deploy all current HCIOpsB VPS services.
#>
[CmdletBinding()]
param(
    [switch]$SkipNginx
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$scriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
$worldsim = Join-Path $scriptRoot 'Deploy-WorldSimVps.ps1'

Write-Host '=== Deploy HCIOpsB services to VPS ===' -ForegroundColor Cyan
& $worldsim -SkipNginx:$SkipNginx.IsPresent
Write-Host ''
Write-Host '=== Done ===' -ForegroundColor Green
