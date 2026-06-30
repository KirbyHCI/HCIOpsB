#Requires -Version 5.1
<#
.SYNOPSIS
    Prepare Workbench for HCI Operation Worthwhile — mission mods only, fully installed.

.DESCRIPTION
    - Keeps only mods from presets/mods.hci-opsb.txt (+ compile deps for HCIFactionsB)
    - Removes other workshop/local addons from the shared E: addon store
    - Junction-links HCIOpsB + external HCIFactionsB (sibling folder) into Workbench
    - Verifies each required mod has a complete install (not a stub)

.EXAMPLE
    .\scripts\Setup-Workbench.ps1
    .\scripts\Setup-Workbench.ps1 -ClearCache
    .\scripts\Setup-Workbench.ps1 -DownloadMissing
#>
[CmdletBinding()]
param(
    [string]$ProjectRoot = '',
    [string]$HCIMissionRoot = '',
    [string]$AddonsDir = '',
    [switch]$ClearCache,
    [switch]$DownloadMissing,
    [switch]$SkipPurge
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $ProjectRoot) { $ProjectRoot = Split-Path -Parent $ScriptRoot }
. (Join-Path $ScriptRoot 'Resolve-FactionsBRoot.ps1')
$HCIOpsBRoot = $ProjectRoot
$FactionsBRoot = Get-HCIFactionsBRoot -ProjectRoot $ProjectRoot
if (-not $HCIMissionRoot) {
    $HCIMissionRoot = Join-Path (Split-Path -Parent $ProjectRoot) 'HCIMission'
}

$ModsListPath = Join-Path $HCIOpsBRoot 'presets\mods.hci-opsb.txt'
$FactionsBCompileListPath = Join-Path $HCIOpsBRoot 'presets\mods.factionsb-compile.txt'
$PathsConfigPath = Join-Path $ScriptRoot 'mods.paths.json'
$CommonPath = Join-Path $ScriptRoot 'HCIPlaytestCommon.ps1'

$DutyShirtRoot = Join-Path $HCIMissionRoot 'hci-duty-shirt'
$DutyShirtGproj = Join-Path $DutyShirtRoot 'addon.gproj'

$LocalProjects = @(
    @{
        Title  = 'HCI Ops B'
        Guid   = '8F3C91D4A6B27E50'
        Folder = 'HCIOpsB_8F3C91D4A6B27E50'
        Path   = $HCIOpsBRoot
        Gproj  = Join-Path $HCIOpsBRoot 'addon.gproj'
    },
    @{
        Title  = 'HCI FactionsB'
        Guid   = '9A7C4D1F3B5F6208'
        Folder = 'HCIFactionsB_9A7C4D1F3B5F6208'
        Path   = $FactionsBRoot
        Gproj  = Join-Path $FactionsBRoot 'addon.gproj'
    },
    @{
        Title       = 'HCI Duty Shirt'
        Guid        = '9A7C4D1E00001008'
        Folder      = 'HCIDutyShirt_9A7C4D1E00001008'
        Path        = $DutyShirtRoot
        Gproj       = $DutyShirtGproj
        CompileOnly = $true
    }
)

$StaleLocalFolders = @(
    'HCIOps_5F2C8A1D9E6B4730'
    'HCIIslandUtilities_7B4E2A1C9D6F8035'
    'HCISonarBulletins_5F2C8A1DA2B3C4E5'
    'HCIPatches_C8F5A3E2B6D47910'
    'HCIFactions_9A7C4D1E3B5F6208'
    'HCIPlaytestFix_7F3A9B2E4C81D5F0'
    'ReloadzVehicles_60CAFAA76E027A42'
    'TierraCaliente_A7F3E2D1C4B58690'
)

$BlockedWorkshopModIds = @(
    '60CAFAA76E027A42' # Reloadz Vehicles — not used by Operation Worthwhile
)

function Read-ModIdList([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path)) {
        throw "Mod list not found: $Path"
    }

    $ids = New-Object 'System.Collections.Generic.List[string]'
    $seen = @{}
    foreach ($line in Get-Content -LiteralPath $Path) {
        $trimmed = $line.Trim()
        if (-not $trimmed -or $trimmed.StartsWith('#')) { continue }
        if ($trimmed -match '^([0-9A-Fa-f]{16})') {
            $id = $Matches[1].ToUpperInvariant()
            if (-not $seen.ContainsKey($id)) {
                $seen[$id] = $true
                [void]$ids.Add($id)
            }
        }
    }
    return ,$ids.ToArray()
}

function Resolve-AddonsDir([string]$Path) {
    if (-not $Path) { return $null }
    $resolved = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Path)
    if (-not (Test-Path -LiteralPath $resolved)) { return $resolved }
    $childAddons = Join-Path $resolved 'addons'
    $hasModFolders = Get-ChildItem -LiteralPath $resolved -Directory -ErrorAction SilentlyContinue |
        Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'ServerData.json') }
    if (-not $hasModFolders -and (Test-Path -LiteralPath $childAddons)) {
        $childHasMods = Get-ChildItem -LiteralPath $childAddons -Directory -ErrorAction SilentlyContinue |
            Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'ServerData.json') }
        if ($childHasMods) { return $childAddons }
    }
    return $resolved
}

function Get-AddonIndex([string]$AddonsDirPath) {
    $index = @{}
    if (-not (Test-Path -LiteralPath $AddonsDirPath)) { return $index }
    foreach ($folder in Get-ChildItem -LiteralPath $AddonsDirPath -Directory -ErrorAction SilentlyContinue) {
        $serverDataPath = Join-Path $folder.FullName 'ServerData.json'
        if (-not (Test-Path -LiteralPath $serverDataPath)) { continue }
        try {
            $json = Get-Content -LiteralPath $serverDataPath -Raw | ConvertFrom-Json
            $id = [string]$json.id
            if ($id) {
                $id = $id.ToUpperInvariant()
                $index[$id] = [pscustomobject]@{
                    Id     = $id
                    Name   = [string]$json.name
                    Path   = $folder.FullName
                    Folder = $folder.Name
                }
            }
        }
        catch { }
    }
    return $index
}

function Get-IncompleteAddonStubs([string]$AddonsDirPath) {
    $stubs = @{}
    if (-not (Test-Path -LiteralPath $AddonsDirPath)) { return $stubs }
    foreach ($dir in Get-ChildItem -LiteralPath $AddonsDirPath -Directory -ErrorAction SilentlyContinue) {
        if ($dir.Name -notmatch '_([0-9A-Fa-f]{16})$') { continue }
        $id = $Matches[1].ToUpperInvariant()
        if (Test-Path -LiteralPath (Join-Path $dir.FullName 'ServerData.json')) { continue }
        if (-not (Test-Path -LiteralPath (Join-Path $dir.FullName 'meta'))) { continue }
        $stubs[$id] = [pscustomobject]@{ Id = $id; Name = $dir.Name; Path = $dir.FullName; Folder = $dir.Name }
    }
    return $stubs
}

function Test-AddonFolderComplete([string]$FolderPath) {
    if (-not (Test-Path -LiteralPath $FolderPath)) { return $false }
    $gprojFiles = @(Get-ChildItem -LiteralPath $FolderPath -Filter '*.gproj' -File -ErrorAction SilentlyContinue)
    $hasGproj = (Test-Path -LiteralPath (Join-Path $FolderPath 'addon.gproj')) -or ($gprojFiles.Length -gt 0)
    $hasServerData = Test-Path -LiteralPath (Join-Path $FolderPath 'ServerData.json')
    return ($hasGproj -and $hasServerData)
}

function Ensure-ProjectJunction {
    param([string]$LinkPath, [string]$TargetPath, [string]$Title)
    if (-not (Test-Path -LiteralPath $TargetPath)) {
        throw "Project folder not found for ${Title}: $TargetPath"
    }
    $targetResolved = (Resolve-Path -LiteralPath $TargetPath).Path
    if (Test-Path -LiteralPath $LinkPath) {
        $item = Get-Item -LiteralPath $LinkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            if ($item.Target -eq $targetResolved) {
                Write-Host "  Linked: $Title (already correct)" -ForegroundColor DarkGray
                return
            }
            Remove-Item -LiteralPath $LinkPath -Force
        }
        else {
            Write-Host "  Replacing stale copy: $Title" -ForegroundColor Yellow
            Remove-Item -LiteralPath $LinkPath -Recurse -Force
        }
    }
    $parent = Split-Path -Parent $LinkPath
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    New-Item -ItemType Junction -Path $LinkPath -Target $targetResolved -Force | Out-Null
    Write-Host "  Linked: $Title" -ForegroundColor Green
    Write-Host "    $LinkPath -> $targetResolved" -ForegroundColor DarkGray
}

function Ensure-AddonsDirectoryJunction {
    param([string]$LinkPath, [string]$TargetPath, [string]$Label)
    $targetResolved = (Resolve-Path -LiteralPath $TargetPath).Path
    if (Test-Path -LiteralPath $LinkPath) {
        $item = Get-Item -LiteralPath $LinkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            $existing = $item.Target
            if ($existing -is [string[]]) { $existing = $existing[0] }
            if ($existing -and (Resolve-Path -LiteralPath $existing).Path -eq $targetResolved) {
                Write-Host "  $Label`: already linked" -ForegroundColor DarkGray
                return
            }
            Remove-Item -LiteralPath $LinkPath -Force
        }
        else {
            Write-Host "  Removing duplicate store: $LinkPath" -ForegroundColor Yellow
            Remove-Item -LiteralPath $LinkPath -Recurse -Force
        }
    }
    $parent = Split-Path -Parent $LinkPath
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    New-Item -ItemType Junction -Path $LinkPath -Target $targetResolved -Force | Out-Null
    Write-Host "  $Label`: linked -> $targetResolved" -ForegroundColor Green
}

function Get-FolderModId([string]$FolderPath, [string]$FolderName) {
    $serverDataPath = Join-Path $FolderPath 'ServerData.json'
    if (Test-Path -LiteralPath $serverDataPath) {
        try {
            $json = Get-Content -LiteralPath $serverDataPath -Raw | ConvertFrom-Json
            if ($json.id) { return [string]$json.id.ToUpperInvariant() }
        }
        catch { }
    }
    if ($FolderName -match '_([0-9A-Fa-f]{16})$') {
        return $Matches[1].ToUpperInvariant()
    }
    return $null
}

function Restore-WorkshopModToAddonStore {
    param(
        [string]$ModId,
        [string]$AddonsDirPath
    )

    if (-not (Test-Path -LiteralPath $CommonPath)) {
        return $false
    }

    . $CommonPath
    $existing = Find-HCIPlaytestModFolder -ModId $ModId -Root $AddonsDirPath
    if ($existing -and (Test-Path -LiteralPath (Join-Path $existing.FullName 'ServerData.json'))) {
        return $true
    }

    $hit = Find-HCIPlaytestModFolderInSearchRoots -ModId $ModId
    if (-not $hit) {
        return $false
    }

    if ((Resolve-Path -LiteralPath $hit.Root).Path -eq (Resolve-Path -LiteralPath $AddonsDirPath).Path) {
        return $true
    }

    $linkPath = Join-Path $AddonsDirPath $hit.Folder.Name
    if (Test-Path -LiteralPath $linkPath) {
        $item = Get-Item -LiteralPath $linkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            Remove-Item -LiteralPath $linkPath -Force
        }
        else {
            Remove-Item -LiteralPath $linkPath -Recurse -Force
        }
    }

    $targetResolved = (Resolve-Path -LiteralPath $hit.Folder.FullName).Path
    New-Item -ItemType Junction -Path $linkPath -Target $targetResolved -Force | Out-Null
    Write-Host "  Restored: $($hit.Folder.Name) ($ModId)" -ForegroundColor Green
    return $true
}

if (-not (Test-Path -LiteralPath $HCIOpsBRoot)) {
    throw "HCIOpsB folder not found: $HCIOpsBRoot"
}

if (-not $AddonsDir) {
    if (Test-Path -LiteralPath $PathsConfigPath) {
        $pathsConfig = Get-Content -LiteralPath $PathsConfigPath -Raw | ConvertFrom-Json
        if ($pathsConfig.workbenchAddonsDir) { $AddonsDir = [string]$pathsConfig.workbenchAddonsDir }
        elseif ($pathsConfig.gameAddonsDir) { $AddonsDir = [string]$pathsConfig.gameAddonsDir }
    }
}
if (-not $AddonsDir) {
    $AddonsDir = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\addons'
}
$AddonsDir = Resolve-AddonsDir -Path $AddonsDir

$workshopModIds = Read-ModIdList -Path $ModsListPath
$factionsbCompileModIds = @()
if (Test-Path -LiteralPath $FactionsBCompileListPath) {
    $factionsbCompileModIds = Read-ModIdList -Path $FactionsBCompileListPath
}

$allowIds = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($id in @($workshopModIds + $factionsbCompileModIds)) { [void]$allowIds.Add($id) }
foreach ($project in $LocalProjects) { [void]$allowIds.Add($project.Guid) }
foreach ($id in $BlockedWorkshopModIds) { [void]$allowIds.Remove($id.ToUpperInvariant()) }

$keepFolders = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($project in $LocalProjects) { [void]$keepFolders.Add($project.Folder) }

$proc = Get-Process -Name 'ArmaReforgerWorkbench' -ErrorAction SilentlyContinue
if ($proc) {
    Write-Host 'WARNING: Close Arma Reforger Workbench before continuing.' -ForegroundColor Yellow
    Write-Host "  PID(s): $(@($proc).Id -join ', ')" -ForegroundColor Yellow
}

Write-Host ''
Write-Host 'HCI Operation Worthwhile — Workbench setup' -ForegroundColor Cyan
Write-Host "Addons store: $AddonsDir" -ForegroundColor DarkGray
Write-Host "Mission mods: $($workshopModIds.Count) workshop + $($factionsbCompileModIds.Count) FactionsB compile + $($LocalProjects.Count) local projects" -ForegroundColor DarkGray

if (-not (Test-Path -LiteralPath $AddonsDir)) {
    New-Item -ItemType Directory -Path $AddonsDir -Force | Out-Null
}

Write-Host ''
Write-Host 'Linking Documents addon folders to primary store ...' -ForegroundColor Cyan
$primaryResolved = (Resolve-Path -LiteralPath $AddonsDir).Path
$docLinks = @(
    (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\addons')
    (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\addons')
)
foreach ($link in $docLinks) {
    if ((Resolve-AddonsDir -Path $link) -ne $primaryResolved) {
        Ensure-AddonsDirectoryJunction -LinkPath $link -TargetPath $primaryResolved -Label (Split-Path (Split-Path $link -Parent) -Leaf)
    }
}

if ($ClearCache) {
    Write-Host ''
    Write-Host 'Clearing Workbench resource cache ...' -ForegroundColor Cyan
    foreach ($profileDir in @(
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile')
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\profile')
    )) {
        foreach ($name in @('resourceDatabase.rdb', 'resourceDatabase.rdb.backup')) {
            $cachePath = Join-Path $profileDir $name
            if (Test-Path -LiteralPath $cachePath) {
                Remove-Item -LiteralPath $cachePath -Force
                Write-Host "  Removed: $cachePath" -ForegroundColor Yellow
            }
        }
    }
}

if (-not $SkipPurge) {
    Write-Host ''
    Write-Host 'Purging non-mission addons (strict allowlist from presets/mods.hci-opsb.txt) ...' -ForegroundColor Cyan
    $removed = 0
    foreach ($folder in @(
        Get-ChildItem -LiteralPath $AddonsDir -Directory -ErrorAction SilentlyContinue
    )) {
        if ($keepFolders.Contains($folder.Name)) { continue }

        $modId = Get-FolderModId -FolderPath $folder.FullName -FolderName $folder.Name
        if ($modId -and $allowIds.Contains($modId)) { continue }

        if ($StaleLocalFolders -contains $folder.Name) {
            Write-Host "  Remove stale: $($folder.Name)" -ForegroundColor Yellow
        }
        elseif ($modId) {
            Write-Host "  Remove extra mod ($modId): $($folder.Name)" -ForegroundColor Yellow
        }
        else {
            Write-Host "  Remove unlisted: $($folder.Name)" -ForegroundColor Yellow
        }

        Remove-Item -LiteralPath $folder.FullName -Recurse -Force -ErrorAction SilentlyContinue
        $removed++
    }
    Write-Host "  Removed $removed folder(s). Allowlist: $($allowIds.Count) mod IDs." -ForegroundColor $(if ($removed) { 'Yellow' } else { 'Green' })

    $remaining = @(Get-ChildItem -LiteralPath $AddonsDir -Directory -ErrorAction SilentlyContinue)
    Write-Host "  Addon folders remaining: $($remaining.Count) (expect ~$($allowIds.Count) after junction link step)" -ForegroundColor DarkGray
}

Write-Host ''
Write-Host 'Linking HCI Operation Worthwhile projects ...' -ForegroundColor Cyan
foreach ($project in $LocalProjects) {
    if (-not (Test-Path -LiteralPath $project.Gproj)) {
        if ($project.CompileOnly) {
            Write-Host "  SKIP (compile-only, missing): $($project.Title) - $($project.Gproj)" -ForegroundColor Yellow
            continue
        }
        throw "Missing gproj: $($project.Gproj)"
    }
    $linkPath = Join-Path $AddonsDir $project.Folder
    Ensure-ProjectJunction -LinkPath $linkPath -TargetPath $project.Path -Title $project.Title
}

Write-Host ''
Write-Host 'Restoring missing workshop mods into addon store ...' -ForegroundColor Cyan
foreach ($id in @($workshopModIds + $factionsbCompileModIds)) {
    if ($BlockedWorkshopModIds | ForEach-Object { $_.ToUpperInvariant() } | Where-Object { $_ -eq $id.ToUpperInvariant() }) {
        continue
    }
    $isLocal = $false
    foreach ($project in $LocalProjects) {
        if ($project.Guid -eq $id) { $isLocal = $true; break }
    }
    if ($isLocal) { continue }
    [void](Restore-WorkshopModToAddonStore -ModId $id -AddonsDirPath $AddonsDir)
}

Write-Host ''
Write-Host 'Verifying workshop mods ...' -ForegroundColor Cyan
$index = Get-AddonIndex -AddonsDirPath $AddonsDir
$stubs = Get-IncompleteAddonStubs -AddonsDirPath $AddonsDir
$missing = New-Object 'System.Collections.Generic.List[string]'
$incomplete = New-Object 'System.Collections.Generic.List[string]'

foreach ($id in @($workshopModIds + $factionsbCompileModIds)) {
    $id = $id.ToUpperInvariant()
    $isLocal = $false
    foreach ($project in $LocalProjects) {
        if ($project.Guid -eq $id) { $isLocal = $true; break }
    }
    if ($isLocal) { continue }

    if ($stubs.ContainsKey($id)) {
        Write-Host "  STUB: $($stubs[$id].Name) ($id)" -ForegroundColor Red
        [void]$incomplete.Add($id)
        continue
    }
    if (-not $index.ContainsKey($id)) {
        Write-Host "  MISSING: $id" -ForegroundColor Red
        [void]$missing.Add($id)
        continue
    }
    $folder = $index[$id].Path
    if (-not (Test-AddonFolderComplete -FolderPath $folder)) {
        Write-Host "  INCOMPLETE: $($index[$id].Name) ($id)" -ForegroundColor Red
        [void]$incomplete.Add($id)
        continue
    }
    Write-Host "  OK: $($index[$id].Name)" -ForegroundColor Green
}

$needDownload = @($missing.ToArray() + $incomplete.ToArray() | Select-Object -Unique)
if ($needDownload.Count -gt 0 -and (Test-Path -LiteralPath $CommonPath)) {
    Write-Host ''
    Write-Host "$($needDownload.Count) mod(s) need download or repair." -ForegroundColor Yellow
    . $CommonPath
    Enable-HCIWorkshopModEntries -ModIds $needDownload
    if ($DownloadMissing) {
        Open-HCIWorkshopModUrls -ModIds $needDownload
        $gameExe = 'E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe'
        if (Test-Path -LiteralPath $gameExe) {
            Write-Host ''
            Write-Host 'Launching Arma Reforger to download enabled mods ...' -ForegroundColor Cyan
            $launchArgs = @(
                '-addonDownloadDir', 'E:\ReforgerAddons'
                '-addonsDir', 'E:\ReforgerAddons\addons'
            )
            foreach ($modId in $needDownload) {
                $launchArgs += '-addons'
                $launchArgs += $modId
            }
            Start-Process -FilePath $gameExe -ArgumentList $launchArgs
        }
    }
    else {
        Write-Host 'Re-run with -DownloadMissing to open Workshop pages and launch the client.' -ForegroundColor DarkGray
    }
}

Write-Host ''
Write-Host 'Workbench steps:' -ForegroundColor Cyan
Write-Host '  1. Open Arma Reforger Tools (Workbench)'
Write-Host "  2. File -> Add Existing -> $($LocalProjects[1].Gproj)"
Write-Host "  3. File -> Add Existing -> $($LocalProjects[0].Gproj)"
Write-Host '  4. F7 HCIFactionsB, then F7 HCIOpsB'
Write-Host "  5. Open mission: $HCIOpsBRoot\Missions\25_HOB_WorthyIslands.conf"
Write-Host '  6. Place HOB_RuntimeGameModeServices.et + HFB_PMC spawn (see docs/WORKBENCH-SETUP.md)'
Write-Host '  7. Addon Manager: load only mods from presets/mods.hci-opsb.txt'
Write-Host ''
Write-Host 'Mod preset file:' -ForegroundColor DarkGray
Write-Host "  $ModsListPath" -ForegroundColor DarkGray

$finalFolders = @(Get-ChildItem -LiteralPath $AddonsDir -Directory -ErrorAction SilentlyContinue)
$expectedMax = $allowIds.Count + 2
if ($finalFolders.Count -gt $expectedMax) {
    Write-Host ''
    Write-Host "ERROR: Addon store still has $($finalFolders.Count) folders (expected <= $expectedMax)." -ForegroundColor Red
    Write-Host 'Close Workbench and re-run Setup-Workbench.ps1' -ForegroundColor Red
    exit 1
}
Write-Host "Enforced: $($finalFolders.Count) addon folders match HCIOpsB allowlist." -ForegroundColor Green

if ($needDownload.Count -gt 0) {
    exit 1
}
