#Requires -Version 5.1
<#
.SYNOPSIS
  Join the HCIOpsB PMC spawn server.

.EXAMPLE
  .\scripts\Join-HCIOpsBPmcSpawn.ps1
#>
[CmdletBinding()]
param(
    [string]$Address = '127.0.0.1',
    [int]$Port = 2001,
    [string]$GamePath,
    [switch]$SkipScriptErrorWatcher
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

$env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBPlaytestModsListPath

function Find-GameExecutable {
    param([string]$CustomPath)

    if ($CustomPath -and (Test-Path -LiteralPath $CustomPath)) {
        return $CustomPath
    }

    foreach ($candidate in @(
        'E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe'
        (Join-Path ${env:ProgramFiles(x86)} 'Steam\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe')
        (Join-Path $env:ProgramFiles 'Steam\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe')
    )) {
        if (Test-Path -LiteralPath $candidate) {
            return $candidate
        }
    }

    throw 'Arma Reforger client not found. Pass -GamePath.'
}

if (Get-Process -Name ArmaReforgerSteam -ErrorAction SilentlyContinue) {
    throw 'Close Arma Reforger first, then run Join-HCIOpsBPmcSpawn.ps1 again.'
}

if (-not (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue)) {
    throw "PMC spawn server is not listening on UDP $Port. Run .\scripts\Start-HCIOpsBPmcSpawn.ps1 first."
}

$gameExe = Find-GameExecutable -CustomPath $GamePath
$modIds = Prepare-HCIOpsBPlaytestClientJoin
Assert-HCIOpsBPlaytestModsMatchServerLog -ClientModIds $modIds
$addonsArg = ($modIds -join ',')
$joinPaths = Get-HCIPlaytestHostJoinPaths
$clientAddonsDir = $joinPaths.AddonsDir

$argumentList = Format-ReforgerServerArgumentString (@(
    '-client', "${Address}:$Port",
    '-addonsDir', $clientAddonsDir,
    '-addons', $addonsArg
) + (Get-HCIPlaytestVmErrorModeArgs))

Write-Host ''
Write-Host "Joining HCIOpsB playtest at ${Address}:$Port" -ForegroundColor Cyan
Write-Host '  mission:   PMC HQ @ Worthy — deploy with J (Game Master)' -ForegroundColor DarkGray
Write-Host "  addons:    $clientAddonsDir" -ForegroundColor DarkGray
Write-Host "  mods:      $($modIds.Count)" -ForegroundColor DarkGray
Write-Host '  in-game:   wait for GM grant, press J, deploy HFB_PMC at spawn point' -ForegroundColor Cyan

if (-not $SkipScriptErrorWatcher) {
    $null = Start-HCIReforgerScriptErrorWatcher
}

Start-Process -FilePath $gameExe -ArgumentList $argumentList -WorkingDirectory (Split-Path -Parent $gameExe)
