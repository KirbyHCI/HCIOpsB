#Requires -Version 5.1
<#
.SYNOPSIS
  Background loop: auto-click Abort on Reforger script-error dialogs.

.EXAMPLE
  .\scripts\Start-ReforgerScriptErrorWatcher.ps1
  .\scripts\Start-ReforgerScriptErrorWatcher.ps1 -PollMs 400 -DurationMinutes 30
#>
[CmdletBinding()]
param(
    [int]$PollMs = 500,
    [int]$DurationMinutes = 0,
    [switch]$Quiet
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
$dismissScript = Join-Path $ScriptRoot 'Dismiss-ReforgerScriptError.ps1'

if (-not (Test-Path -LiteralPath $dismissScript)) {
    throw "Missing $dismissScript"
}

$deadline = if ($DurationMinutes -gt 0) { (Get-Date).AddMinutes($DurationMinutes) } else { $null }

if (-not $Quiet) {
    Write-Host 'Reforger script-error watcher running (Abort auto-click).' -ForegroundColor Cyan
    Write-Host "  poll: ${PollMs}ms | duration: $(if ($deadline) { "${DurationMinutes} min" } else { 'until Ctrl+C' })" -ForegroundColor DarkGray
}

$total = 0
while ($true) {
    $n = & $dismissScript 2>$null
    if ($n -gt 0) {
        $total += $n
        if (-not $Quiet) {
            Write-Host "  dismissed $n dialog(s) (session total: $total)" -ForegroundColor Yellow
        }
    }
    if ($deadline -and (Get-Date) -ge $deadline) { break }
    Start-Sleep -Milliseconds $PollMs
}

if (-not $Quiet) {
    Write-Host "Watcher done. Total dismissed: $total" -ForegroundColor Green
}

return $total
