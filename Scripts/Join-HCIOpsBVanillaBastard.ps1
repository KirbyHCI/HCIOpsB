#Requires -Version 5.1
<#
.SYNOPSIS
  Join the local vanilla bastard dedicated server (mission 28).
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

function Find-GameExecutable {
    param([string]$CustomPath)

    if ($CustomPath -and (Test-Path -LiteralPath $CustomPath)) { return $CustomPath }

    foreach ($candidate in @(
        'E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe'
        (Join-Path ${env:ProgramFiles(x86)} 'Steam\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe')
        (Join-Path $env:ProgramFiles 'Steam\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe')
    )) {
        if (Test-Path -LiteralPath $candidate) { return $candidate }
    }

    throw 'Arma Reforger client not found. Pass -GamePath.'
}

if (-not (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue)) {
    throw "Vanilla bastard server is not listening on UDP $Port. Run .\scripts\Start-HCIOpsBVanillaBastard.ps1 -Join"
}

if (Get-Process -Name ArmaReforgerSteam -ErrorAction SilentlyContinue) {
    throw 'Close Arma Reforger first, then run Join-HCIOpsBVanillaBastard.ps1 again.'
}

$gameExe = Find-GameExecutable -CustomPath $GamePath
$modIds = Prepare-HCIOpsBVanillaBastardClientJoin
Assert-HCIOpsBPlaytestModsMatchServerLog -ClientModIds $modIds -ScenarioHint '28_VanillaBastard'
$joinPaths = Get-HCIPlaytestHostJoinPaths

$argumentList = Format-ReforgerServerArgumentString (@(
    '-client', "${Address}:$Port",
    '-addonsDir', $joinPaths.AddonsDir,
    '-addons', ($modIds -join ',')
) + (Get-HCIPlaytestVmErrorModeArgs))

Write-Host ''
Write-Host "Joining vanilla bastard at ${Address}:$Port" -ForegroundColor Cyan
Write-Host "  addonsDir: $($joinPaths.AddonsDir)" -ForegroundColor DarkGray
Write-Host "  mods:      $($modIds.Count)" -ForegroundColor DarkGray

if (-not $SkipScriptErrorWatcher) {
    $null = Start-HCIReforgerScriptErrorWatcher
}

Start-Process -FilePath $gameExe -ArgumentList $argumentList -WorkingDirectory (Split-Path -Parent $gameExe)
