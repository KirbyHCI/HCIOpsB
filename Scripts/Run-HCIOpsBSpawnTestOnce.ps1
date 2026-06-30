#Requires -Version 5.1
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

Get-Process -Name ArmaReforgerServer, ArmaReforgerSteam -ErrorAction SilentlyContinue | Stop-Process -Force
Start-Sleep 2

Start-HCIOpsBSpawnTestServer -BindPort 2001 | Out-Null

$deadline = (Get-Date).AddMinutes(8)
$session = ''
while ((Get-Date) -lt $deadline) {
    if (-not (Get-Process -Name ArmaReforgerServer -ErrorAction SilentlyContinue)) {
        Write-Host 'SERVER DIED' -ForegroundColor Red
        exit 1
    }
    $latest = Get-ChildItem (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer-HCIOpsB\logs') -Directory -Filter 'logs_*' |
        Sort-Object Name -Descending | Select-Object -First 1
    if ($latest) {
        $console = Join-Path $latest.FullName 'console.log'
        if (Test-Path -LiteralPath $console) {
            if (Select-String -LiteralPath $console -Pattern 'Unable to initialize|Can.t compile' -Quiet) {
                Write-Host 'SERVER FAILED TO INIT' -ForegroundColor Red
                Get-Content -LiteralPath $console -Tail 10
                exit 1
            }
            if (Select-String -LiteralPath $console -Pattern 'OnGameStateChanged = GAME' -Quiet) {
                $session = $latest.Name
                Write-Host "GAME OK: $session" -ForegroundColor Green
                break
            }
        }
    }
    Start-Sleep 5
}

if (-not $session) {
    Write-Host 'SERVER GAME TIMEOUT' -ForegroundColor Red
    exit 1
}

$joinStarted = Get-Date
Start-Sleep 3
& (Join-Path $ScriptRoot 'Join-HCIOpsBSpawnTest.ps1') -SkipScriptErrorWatcher

$joinDeadline = (Get-Date).AddMinutes(5)
while ((Get-Date) -lt $joinDeadline) {
    $cl = Get-ChildItem (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\logs') -Directory -Filter 'logs_*' |
        Where-Object { $_.LastWriteTime -ge $joinStarted } |
        Sort-Object Name -Descending | Select-Object -First 1
    if ($cl) {
        $cc = Join-Path $cl.FullName 'console.log'
        if (Test-Path -LiteralPath $cc) {
            $tail = Get-Content -LiteralPath $cc -Tail 30
            if ($tail -match 'OnGameStateChanged = GAME|PlaytestClientPossess: in body|PlaytestSpawn: player') {
                Write-Host "JOIN OK: $($cl.Name)" -ForegroundColor Green
                exit 0
            }
            if ($tail -match 'Can.t compile|Unable to initialize the game') {
                Write-Host 'CLIENT FAILED TO INIT' -ForegroundColor Red
                $tail
                exit 1
            }
            if ($tail -match 'possibly unauthorized client') {
                Write-Host 'JOIN BLOCKED: unauthorized client kick loop (check server log)' -ForegroundColor Red
                exit 1
            }
        }
    }
    Start-Sleep 4
}

Write-Host 'JOIN TIMEOUT' -ForegroundColor Red
exit 1
