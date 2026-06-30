#Requires -Version 5.1
Set-StrictMode -Version Latest

$script:HCIOpsBPlaytestRoot = Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot 'HCIPlaytestCommon.ps1')
. (Join-Path $PSScriptRoot 'Resolve-FactionsBRoot.ps1')

function Get-HCIPlaytestLocalModIds {
    return @(
        '8F3C91D4A6B27E50'  # HCIOpsB (local mission addon)
    )
}

function Get-HCIOpsBPlaytestModsListPath {
    return Join-Path $script:HCIOpsBPlaytestRoot 'presets\mods.hci-opsb.txt'
}

function Read-HCIOpsBModIdList {
    param([string]$Path)

    if (-not (Test-Path -LiteralPath $Path)) {
        return @()
    }

    return @(
        Get-Content -LiteralPath $Path |
            ForEach-Object { $_.Trim().ToUpper() } |
            Where-Object { $_ -match '^[0-9A-F]{16}$' }
    )
}

function Get-HCIOpsBPlaytestLaunchModIds {
    $ids = [ordered]@{}
    foreach ($path in @(
        (Get-HCIOpsBPlaytestModsListPath)
        (Join-Path $script:HCIOpsBPlaytestRoot 'presets\mods.factionsb-compile.txt')
    )) {
        foreach ($modId in (Read-HCIOpsBModIdList -Path $path)) {
            $ids[$modId] = $true
        }
    }
    foreach ($modId in (Get-HCIPlaytestLocalModIds)) {
        $ids[$modId.ToUpperInvariant()] = $true
    }
    return @($ids.Keys)
}

function Ensure-HCIOpsBServerResourceDatabase {
    param(
        [string]$SourceRoot = $script:HCIOpsBPlaytestRoot,
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    $destRoot = Join-Path $ServerAddonsDir 'HCIOpsB_8F3C91D4A6B27E50'
    $destRdb = Join-Path $destRoot 'resourceDatabase.rdb'
    $sourceRdb = Join-Path $SourceRoot 'resourceDatabase.rdb'

    if (Test-Path -LiteralPath $sourceRdb) {
        Copy-Item -LiteralPath $sourceRdb -Destination $destRdb -Force
        Write-Host "  HCIOpsB resourceDatabase.rdb -> server deploy" -ForegroundColor Green
        return
    }

    if (Test-Path -LiteralPath $destRdb) {
        Write-Host "  HCIOpsB resourceDatabase.rdb already on server" -ForegroundColor DarkGray
        return
    }

    throw @"
HCIOpsB resourceDatabase.rdb is missing.

The dedicated server needs it to resolve prefab GUIDs (HOB_RuntimeGameModeServices, etc.).

Once:
  1. Open Workbench -> HCIOpsB -> F7 compile
  2. Confirm E:\Workspace\HCIOpsB\resourceDatabase.rdb exists
  3. Re-run .\scripts\Start-HCIOpsBPlaytest.ps1
"@
}

function Install-HCIOpsBServerProjects {
    $serverAddonsDir = Get-HCIServerAddonsDir
    if (-not (Test-Path -LiteralPath $serverAddonsDir)) {
        New-Item -ItemType Directory -Path $serverAddonsDir -Force | Out-Null
    }

    $factionsRoot = Get-HCIFactionsBRoot -ProjectRoot $script:HCIOpsBPlaytestRoot
    $projects = @(
        @{
            Folder = 'HCIOpsB_8F3C91D4A6B27E50'
            Title  = 'HCI Ops B'
            Path   = $script:HCIOpsBPlaytestRoot
        },
        @{
            Folder = 'HCIFactionsB_9A7C4D1F3B5F6208'
            Title  = 'HCI FactionsB'
            Path   = $factionsRoot
        }
    )

    Write-Host ''
    Write-Host 'Deploying HCIOpsB + HCIFactionsB to server addons ...' -ForegroundColor Cyan
    foreach ($project in $projects) {
        $destPath = Join-Path $serverAddonsDir $project.Folder
        Copy-HCIPlaytestProjectSnapshot -SourcePath $project.Path -DestPath $destPath -Title $project.Title
    }

    Ensure-HCIOpsBServerResourceDatabase -SourceRoot $script:HCIOpsBPlaytestRoot -ServerAddonsDir $serverAddonsDir

    $versions = Get-HCILocalPlaytestModVersions
    if ($versions.ContainsKey('8F3C91D4A6B27E50')) {
        Write-HCILocalModServerData -FolderPath (Join-Path $serverAddonsDir 'HCIOpsB_8F3C91D4A6B27E50') `
            -ModId '8F3C91D4A6B27E50' -Name 'HCI Ops B' -Version $versions['8F3C91D4A6B27E50']
    }

    Write-Host "  Server addons: $serverAddonsDir" -ForegroundColor DarkGray
}

function Start-HCIOpsBDedicatedServer {
    param(
        [string]$ScenarioId = '{8F3C91D400000003}Missions/25_HOB_WorthyIslands.conf',
        [string]$ServerProfileName = 'ArmaReforgerServer-HCIOpsB',
        [int]$BindPort = 2001,
        [string]$ServerPath = ''
    )

    $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBPlaytestModsListPath
    Set-HCIPlaytestRelaxedModValidation -Enabled $true

    Install-HCIOpsBServerProjects
    Quarantine-HCIPlaytestAmbientMods
    Ensure-HCIPlaytestClientAddonsJunction

    $modIds = Get-HCIOpsBPlaytestLaunchModIds
    $missing = Sync-HCIPlaytestServerModFolders -ModIds $modIds
    if ($missing.Count -gt 0) {
        throw @"
Server is missing $($missing.Count) required mod folder(s):
  $($missing -join ', ')

Subscribe/download them in Workbench (or Steam), then re-run Start-HCIOpsBPlaytest.
Known blocker from last crash: 65EF16962A8D9840 (Press Gear - Expanded).
"@
    }

    $serverExe = if ($ServerPath) { $ServerPath } else { Get-HCIReforgerServerExePath }
    if (-not $serverExe -or -not (Test-Path -LiteralPath $serverExe)) {
        throw @"
Arma Reforger Server not found.
Install from Steam -> Tools -> Arma Reforger Server
"@
    }

    $addonsRoot = Get-HCIServerAddonsDir
    $serverDir = Split-Path -Parent $serverExe
    $addonsArg = ($modIds -join ',')
    $argumentList = Format-ReforgerServerArgumentString (@(
        '-profile', $ServerProfileName,
        '-bindPort', "$BindPort",
        '-bindIP', '0.0.0.0',
        '-server', $ScenarioId,
        '-addonsDir', $addonsRoot,
        '-addons', $addonsArg
    ) + (Get-HCIPlaytestVmErrorModeArgs))

    Write-Host ''
    Write-Host 'Starting HCIOpsB dedicated server (no Workbench)' -ForegroundColor Cyan
    Write-Host "  scenario:  $ScenarioId" -ForegroundColor DarkGray
    Write-Host "  addonsDir: $addonsRoot" -ForegroundColor DarkGray
    Write-Host "  mods:      $($modIds.Count)" -ForegroundColor DarkGray
    Write-Host "  port:      UDP $BindPort" -ForegroundColor DarkGray

    $existing = Get-Process -Name ArmaReforgerServer -ErrorAction SilentlyContinue
    if ($existing -and (Get-NetUDPEndpoint -LocalPort $BindPort -ErrorAction SilentlyContinue)) {
        Write-Host ''
        Write-Host "Server already listening on UDP $BindPort (PID $($existing.Id))." -ForegroundColor Green
        return $existing
    }

    $proc = Start-Process -FilePath $serverExe `
        -ArgumentList $argumentList `
        -WorkingDirectory $serverDir `
        -WindowStyle Normal `
        -PassThru

    $script:HCIPlaytestScriptErrorWatcher = Start-HCIReforgerScriptErrorWatcher

    Write-Host ''
    Write-Host "Server started (PID $($proc.Id))." -ForegroundColor Green
    Write-Host 'Wait for the server console to finish loading the world, then join.' -ForegroundColor Yellow
    return $proc
}
