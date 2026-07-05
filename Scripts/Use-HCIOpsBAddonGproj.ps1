#Requires -Version 5.1
<#
.SYNOPSIS
    Swap active addon.gproj between full ops stack and vanilla-core (no HCIFactionsB).

.EXAMPLE
    .\scripts\Use-HCIOpsBAddonGproj.ps1 -Variant Full
    .\scripts\Use-HCIOpsBAddonGproj.ps1 -Variant VanillaCore
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('Full', 'VanillaCore')]
    [string]$Variant
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$activePath = Join-Path $repoRoot 'addon.gproj'
$fullPath = Join-Path $repoRoot 'config\addon.gproj.full'
$corePath = Join-Path $repoRoot 'config\addon.gproj.vanilla-core'

if (-not (Test-Path -LiteralPath $fullPath)) {
    Copy-Item -LiteralPath $activePath -Destination $fullPath -Force
}

$sourcePath = if ($Variant -eq 'Full') { $fullPath } else { $corePath }
if (-not (Test-Path -LiteralPath $sourcePath)) {
    throw "Missing gproj variant: $sourcePath"
}

Copy-Item -LiteralPath $sourcePath -Destination $activePath -Force
Write-Host "addon.gproj <- $Variant ($([IO.Path]::GetFileName($sourcePath)))" -ForegroundColor Green
