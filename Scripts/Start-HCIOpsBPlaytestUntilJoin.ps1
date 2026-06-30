#Requires -Version 5.1
<#
.SYNOPSIS
  Start HCIOpsB server, join client, retry until GAME or max attempts.

.EXAMPLE
  .\scripts\Start-HCIOpsBPlaytestUntilJoin.ps1
  .\scripts\Start-HCIOpsBPlaytestUntilJoin.ps1 -MaxAttempts 5
#>
[CmdletBinding()]
param(
    [int]$MaxAttempts = 8,
    [int]$ServerReadyTimeoutSec = 420,
    [int]$JoinTimeoutSec = 240,
    [int]$Port = 2001,
    [switch]$NoDiscord
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
. (Join-Path $ScriptRoot 'HCIOpsBPlaytestCommon.ps1')

$serverLogRoot = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer-HCIOpsB\logs'
$clientLogRoot = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\logs'

function Send-HCIOpsBDiscord {
    param([string]$Message)
    if ($NoDiscord) { return }
    try {
        $envFile = 'E:\Workspace\ERIS2\backend\.env'
        $secret = $null
        foreach ($line in Get-Content -LiteralPath $envFile) {
            if ($line -match '^(CURSOR_API_KEY|CURSOR_RELAY_SECRET)=(.+)$') {
                $secret = $Matches[2].Trim().Trim('"')
                break
            }
        }
        if (-not $secret) { return }
        $body = @{
            message             = $Message
            discord_external_id = '249232514844065809'
        } | ConvertTo-Json
        Invoke-RestMethod -Method POST -Uri 'http://127.0.0.1:8000/api/exec/cursor-relay/send' `
            -Headers @{ 'X-Cursor-Relay-Secret' = $secret } `
            -ContentType 'application/json' -Body $body | Out-Null
    }
    catch {
        Write-Host "  Discord relay failed: $($_.Exception.Message)" -ForegroundColor DarkYellow
    }
}

function Stop-HCIOpsBPlaytestProcesses {
    foreach ($name in @('ArmaReforgerSteam', 'ArmaReforgerServer')) {
        Get-Process -Name $name -ErrorAction SilentlyContinue | ForEach-Object {
            Write-Host "  Stopping $($_.ProcessName) PID $($_.Id)" -ForegroundColor Yellow
            Stop-Process -Id $_.Id -Force -ErrorAction SilentlyContinue
        }
    }
    Start-Sleep -Seconds 3
}

function Get-LatestLogSession {
    param([string]$LogsRoot)
    if (-not (Test-Path -LiteralPath $LogsRoot)) { return $null }
    return Get-ChildItem -LiteralPath $LogsRoot -Directory -Filter 'logs_*' -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending |
        Select-Object -First 1
}

function Wait-HCIOpsBServerReady {
    param([int]$TimeoutSec)
    $deadline = (Get-Date).AddSeconds($TimeoutSec)
    $baseline = Get-LatestLogSession -LogsRoot $serverLogRoot
    $baselineName = if ($baseline) { $baseline.Name } else { '' }

    while ((Get-Date) -lt $deadline) {
        if (Get-NetUDPEndpoint -LocalPort $Port -ErrorAction SilentlyContinue) {
            $session = Get-LatestLogSession -LogsRoot $serverLogRoot
            if ($session) {
                $console = Join-Path $session.FullName 'console.log'
                if (Test-Path -LiteralPath $console) {
                    if (Select-String -LiteralPath $console -Pattern 'OnGameStateChanged = GAME' -Quiet) {
                        return $session.Name
                    }
                }
            }
        }
        Start-Sleep -Seconds 5
    }
    return $null
}

function Wait-HCIOpsBClientJoin {
    param(
        [string]$ClientSessionBefore,
        [int]$TimeoutSec
    )
    $deadline = (Get-Date).AddSeconds($TimeoutSec)

    while ((Get-Date) -lt $deadline) {
        try {
            & (Join-Path $ScriptRoot 'Dismiss-ReforgerScriptError.ps1') | Out-Null
        }
        catch { }

        $session = Get-LatestLogSession -LogsRoot $clientLogRoot
        if (-not $session -or $session.Name -eq $ClientSessionBefore) {
            Start-Sleep -Seconds 4
            continue
        }

        $console = Join-Path $session.FullName 'console.log'
        if (-not (Test-Path -LiteralPath $console)) {
            Start-Sleep -Seconds 4
            continue
        }

        if (Select-String -LiteralPath $console -Pattern 'OnGameStateChanged = GAME' -Quiet) {
            return @{ Ok = $true; Session = $session.Name; Reason = 'GAME' }
        }
        if (Select-String -LiteralPath $console -Pattern 'PlaytestClientPossess: in body' -Quiet) {
            return @{ Ok = $true; Session = $session.Name; Reason = 'possessed' }
        }
        if (Select-String -LiteralPath $console -Pattern 'Entered online game state' -Quiet) {
            return @{ Ok = $true; Session = $session.Name; Reason = 'online' }
        }

        $serverSession = Get-LatestLogSession -LogsRoot $serverLogRoot
        if ($serverSession) {
            $srvConsole = Join-Path $serverSession.FullName 'console.log'
            if ((Test-Path -LiteralPath $srvConsole) -and
                (Select-String -LiteralPath $srvConsole -Pattern 'PlaytestSpawn: player \d+ spawned' -Quiet)) {
                return @{ Ok = $true; Session = $session.Name; Reason = 'server spawn' }
            }
        }
        if (Select-String -LiteralPath $console -Pattern 'connection timeout|Connection timed out' -Quiet) {
            return @{ Ok = $false; Session = $session.Name; Reason = 'connection timeout' }
        }

        $serverSession = Get-LatestLogSession -LogsRoot $serverLogRoot
        if ($serverSession) {
            $srvConsole = Join-Path $serverSession.FullName 'console.log'
            if (Test-Path -LiteralPath $srvConsole) {
                if (Select-String -LiteralPath $srvConsole -Pattern 'Application hangs|Application crashed' -Quiet) {
                    return @{ Ok = $false; Session = $session.Name; Reason = 'server crash/hang' }
                }
            }
        }

        Start-Sleep -Seconds 4
    }

    return @{ Ok = $false; Session = ''; Reason = 'join timeout' }
}

Send-HCIOpsBDiscord -Message "HCIOpsB autoloop starting (max $MaxAttempts attempts)."

for ($attempt = 1; $attempt -le $MaxAttempts; $attempt++) {
    Write-Host ''
    Write-Host "=== Attempt $attempt / $MaxAttempts ===" -ForegroundColor Cyan
    Send-HCIOpsBDiscord -Message "Attempt $attempt/$MaxAttempts - restarting server + join."

    Stop-HCIOpsBPlaytestProcesses

    try {
        Start-HCIOpsBDedicatedServer | Out-Null
    }
    catch {
        $msg = "Attempt $attempt failed at server start: $($_.Exception.Message)"
        Write-Host $msg -ForegroundColor Red
        Send-HCIOpsBDiscord -Message $msg
        continue
    }

    $serverSession = Wait-HCIOpsBServerReady -TimeoutSec $ServerReadyTimeoutSec
    if (-not $serverSession) {
        $msg = "Attempt $attempt - server never reached GAME on port $Port."
        Write-Host $msg -ForegroundColor Red
        Send-HCIOpsBDiscord -Message $msg
        continue
    }

    Write-Host "Server ready ($serverSession)" -ForegroundColor Green
    Send-HCIOpsBDiscord -Message "Server GAME on :$Port ($serverSession). Launching client..."

    $clientBefore = (Get-LatestLogSession -LogsRoot $clientLogRoot).Name
    & (Join-Path $ScriptRoot 'Join-HCIOpsBPlaytest.ps1') -SkipScriptErrorWatcher

    $result = Wait-HCIOpsBClientJoin -ClientSessionBefore $clientBefore -TimeoutSec $JoinTimeoutSec

    if ($result.Ok) {
        $msg = "JOIN OK - client reached GAME ($($result.Session)). HCIOpsB playtest is up on 127.0.0.1:$Port."
        Write-Host $msg -ForegroundColor Green
        Send-HCIOpsBDiscord -Message $msg
        exit 0
    }

    $msg = "Attempt $attempt join failed: $($result.Reason)."
    Write-Host $msg -ForegroundColor Red
    Send-HCIOpsBDiscord -Message $msg
}

$fail = "HCIOpsB autoloop exhausted $MaxAttempts attempts without a successful join."
Write-Host $fail -ForegroundColor Red
Send-HCIOpsBDiscord -Message $fail
exit 1
