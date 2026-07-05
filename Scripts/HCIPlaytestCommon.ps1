#Requires -Version 5.1
# Shared helpers for HCI Ops co-op playtest scripts.

Set-StrictMode -Version Latest

$script:HCIAddonsPathsConfigCache = $null
$script:HCIPlaytestScenarioId = '{5F2C8A1D00000003}Missions/25_HO_WorthyIslands.conf'
$script:HCIPlaytestPassword = 'hci424'
$script:HCIPlaytestAdminPassword = 'hci424'
$script:HCIPlaytestAdminSteamIds = @(
    '76561197991815297'  # KirbyHCI host
)
$script:HCIPlaytestPort = 2001
$script:HCIPlaytestServerName = '[HCI] Worthy Islands playtest'
$script:HCIPlaytestRelaxedModValidation = $false

function Set-HCIPlaytestRelaxedModValidation {
    param([bool]$Enabled = $true)

    $script:HCIPlaytestRelaxedModValidation = $Enabled
}

function Test-HCIPlaytestRelaxedModValidation {
    return [bool]$script:HCIPlaytestRelaxedModValidation
}

function Get-HCIPlaytestRepoRoot {
    param([string]$ScriptRoot = $PSScriptRoot)
    return Split-Path -Parent $ScriptRoot
}

function Get-HCISitePublicUrls {
    param([string]$RepoRoot = '')

    if (-not $RepoRoot) {
        $RepoRoot = Get-HCIPlaytestRepoRoot -ScriptRoot $PSScriptRoot
    }

    $configPath = Join-Path $RepoRoot 'Config\site.public.json'
    if (-not (Test-Path -LiteralPath $configPath)) {
        return [pscustomobject]@{
            baseUrl   = 'https://hitcorp-intl.com'
            hub       = 'https://hitcorp-intl.com/arma/'
            desk      = 'https://hitcorp-intl.com/desk'
            finance   = 'https://hitcorp-intl.com/desk/finance'
            drone     = 'https://hitcorp-intl.com/desk/drone'
            map       = 'https://hitcorp-intl.com/desk/map'
            strategic = 'https://hitcorp-intl.com/strategic'
            radio     = 'https://hitcorp-intl.com/broadcast/radio/'
        }
    }

    $json = Get-Content -LiteralPath $configPath -Raw -Encoding UTF8 | ConvertFrom-Json
    return [pscustomobject]@{
        baseUrl   = [string]$json.baseUrl
        hub       = [string]$json.hub
        desk      = [string]$json.desk
        finance   = [string]$json.finance
        drone     = [string]$json.drone
        map       = [string]$json.map
        strategic = [string]$json.strategic
        radio     = [string]$json.radio
    }
}

function Write-HCISitePublicUrls {
    param(
        [string]$RepoRoot = '',
        [switch]$OpenHub
    )

    $site = Get-HCISitePublicUrls -RepoRoot $RepoRoot

    Write-Host ''
    Write-Host 'HCI analyst site (live — bookmark these)' -ForegroundColor Cyan
    Write-Host "  Hub           $($site.hub)"
    Write-Host "  Ops desk      $($site.desk)"
    Write-Host "  Finance       $($site.finance)"
    Write-Host "  Web drone     $($site.drone)"
    Write-Host "  Satellite map $($site.map)"
    Write-Host "  Strategic     $($site.strategic)"
    Write-Host "  Field radio   $($site.radio)"

    if ($OpenHub) {
        Start-Process $site.hub
    }

    return $site
}

function Get-HCIPlaytestModsListPath {
    param([string]$ScriptRoot = $PSScriptRoot)
    return Join-Path $ScriptRoot 'mods.hci.txt'
}

function Get-HCIPlaytestActiveModsListPath {
    param([string]$ScriptRoot = $PSScriptRoot)
    return Join-Path $ScriptRoot 'mods.hci.active.txt'
}

function Get-HCIAddonsPathsConfig {
    param([string]$ScriptRoot = $PSScriptRoot)

    if ($script:HCIAddonsPathsConfigCache) {
        return $script:HCIAddonsPathsConfigCache
    }

    $primary = 'E:\ReforgerAddons\addons'
    $download = 'E:\ReforgerAddons'
    $configPath = Join-Path $ScriptRoot 'mods.paths.json'
    if (Test-Path -LiteralPath $configPath) {
        try {
            $cfg = Get-Content -LiteralPath $configPath -Raw | ConvertFrom-Json
            foreach ($prop in @('primaryAddonsDir', 'serverAddonsDir', 'gameAddonsDir', 'workbenchAddonsDir')) {
                $value = [string]$cfg.$prop
                if ($value) {
                    $primary = $value
                    break
                }
            }
            if ($cfg.downloadDir) {
                $download = [string]$cfg.downloadDir
            }
        }
        catch { }
    }

    $script:HCIAddonsPathsConfigCache = [pscustomobject]@{
        PrimaryAddonsDir = $primary
        DownloadDir      = $download
    }
    return $script:HCIAddonsPathsConfigCache
}

function Resolve-HCIAddonsDirPath {
    param([string]$Path)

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

function Get-HCIPrimaryAddonsDir {
    param([string]$ScriptRoot = $PSScriptRoot)

    $cfg = Get-HCIAddonsPathsConfig -ScriptRoot $ScriptRoot
    $resolved = Resolve-HCIAddonsDirPath -Path $cfg.PrimaryAddonsDir
    if (-not (Test-Path -LiteralPath $resolved)) {
        New-Item -ItemType Directory -Path $resolved -Force | Out-Null
    }
    return (Resolve-Path -LiteralPath $resolved).Path
}

function Get-HCIServerAddonsDir {
    return Get-HCIPrimaryAddonsDir
}

function Get-HCIPlaytestLocalModIds {
    return @(
        '5F2C8A1D9E6B4730'  # HCI Ops
        '7B4E2A1C9D6F8035'  # HCI Island Utilities (before Ops — Ops gproj depends on this)
        '9A7C4D1E3B5F6208'  # HCI Factions (contractor clothing + HF characters)
        'C8F5A3E2B6D47910'  # HCI Patches (velcro / sleeve source art)
        '9A7C4D1E00001008'  # HCI Duty Shirt (2-pocket standalone; replaces PoliceUniforms for Recon parent mesh)
        '7F3A9B2E4C81D5F0'  # HCI Playtest Fix — US inventory catalog override (must load last among local mods)
    )
}

function Get-HCIPlaytestServerDependencyModIds {
    return @(
        # Car Radio4All omitted — HCI custom vehicle FM; see mods.hci-sonar-vehicle-trial.txt
    )
}

function Get-HCIPlaytestQuarantineAddonsDir {
    $dir = 'E:\ReforgerAddons\_quarantine\off-playtest'
    if (Test-Path -LiteralPath $dir) {
        return $dir
    }
    return $null
}

function Get-HCIPlaytestServerAddonSourceRoots {
    $roots = @(
        (Get-HCIPrimaryAddonsDir)
    )
    $addonsParent = Split-Path -Parent (Get-HCIPrimaryAddonsDir)
    foreach ($subdir in @(
        '_quarantine\off-playtest'
        '_quarantine-playtest-extra'
        '_quarantine-playtest'
    )) {
        $dir = Join-Path $addonsParent $subdir
        if (Test-Path -LiteralPath $dir) {
            $roots += $dir
        }
    }
    return $roots | Where-Object { $_ } | Select-Object -Unique
}

function Find-HCIPlaytestModFolder {
    param(
        [string]$ModId,
        [string]$Root
    )

    if (-not (Test-Path -LiteralPath $Root)) {
        return $null
    }

    return Get-ChildItem -LiteralPath $Root -Directory -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -like "*_${ModId}" } |
        Select-Object -First 1
}

function Find-HCIPlaytestModFolderInSearchRoots {
    param(
        [string]$ModId,
        [string[]]$SearchRoots = (Get-HCIPlaytestAddonSearchRoots)
    )

    foreach ($root in $SearchRoots) {
        $hit = Find-HCIPlaytestModFolder -ModId $ModId -Root $root
        if ($hit) {
            return [pscustomobject]@{
                Folder = $hit
                Root   = $root
            }
        }
    }
    return $null
}

function Sync-HCIPlaytestServerModFolders {
    param(
        [string[]]$ModIds,
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    $serverAddonsDir = $ServerAddonsDir
    if (-not (Test-Path -LiteralPath $serverAddonsDir)) {
        New-Item -ItemType Directory -Path $serverAddonsDir -Force | Out-Null
    }

    $sourceRoots = Get-HCIPlaytestServerAddonSourceRoots
    $missing = New-Object System.Collections.Generic.List[string]

    foreach ($modId in ($ModIds | Select-Object -Unique)) {
        if (Find-HCIPlaytestModFolder -ModId $modId -Root $serverAddonsDir) {
            continue
        }

        $source = $null
        foreach ($root in $sourceRoots) {
            $hit = Find-HCIPlaytestModFolder -ModId $modId -Root $root
            if ($hit) {
                $source = $hit
                break
            }
        }

        if (-not $source) {
            [void]$missing.Add($modId)
            continue
        }

        $target = Join-Path $serverAddonsDir $source.Name
        Write-Host "  Sync mod: $($source.Name)" -ForegroundColor DarkGray
        Copy-Item -LiteralPath $source.FullName -Destination $target -Recurse -Force
    }

    return ,@($missing)
}

function Get-HCIPlaytestModNameMap {
    param([string]$ModsListPath)

    $map = @{}
    if (-not (Test-Path -LiteralPath $ModsListPath)) {
        return $map
    }

    $pendingName = $null
    foreach ($line in Get-Content -LiteralPath $ModsListPath) {
        $trim = $line.Trim()
        if ($trim -match '^#\s*(.+)$' -and $trim -notmatch '^#\s*Count:') {
            $pendingName = $Matches[1].Trim()
            continue
        }
        if ($trim -match '^[0-9A-F]{16}$') {
            $map[$trim.ToUpperInvariant()] = if ($pendingName) { $pendingName } else { $trim }
            $pendingName = $null
        }
    }

    return $map
}

function Enable-HCIWorkshopModEntries {
    param(
        [string[]]$ModIds,
        [string]$WorkshopDir = ''
    )

    if (-not $WorkshopDir) {
        $profileRoot = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\profile'
        $saveRoot = Join-Path $profileRoot '.save'
        $saveDir = Get-ChildItem -LiteralPath $saveRoot -Directory -ErrorAction SilentlyContinue |
            Where-Object { $_.Name -like 'app1874880_user*' } |
            Sort-Object Name -Descending |
            Select-Object -First 1
        if (-not $saveDir) {
            throw "Reforger client profile not found under $saveRoot"
        }
        $WorkshopDir = Join-Path $saveDir.FullName 'workshop'
    }

    if (-not (Test-Path -LiteralPath $WorkshopDir)) {
        New-Item -ItemType Directory -Path $WorkshopDir -Force | Out-Null
    }

    foreach ($modId in ($ModIds | Select-Object -Unique)) {
        $file = Join-Path $WorkshopDir ("I{0}.json" -f $modId.ToUpperInvariant())
        $obj = [ordered]@{
            m_bIsEnabled  = $true
            m_bIsFavorite = $false
            m_bIsBlocked  = $false
            m_fMyRating   = -1.0
        }
        $utf8NoBom = New-Object System.Text.UTF8Encoding $false
        [System.IO.File]::WriteAllText($file, (($obj | ConvertTo-Json -Compress) + "`n"), $utf8NoBom)
    }

    Write-Host "Workshop entries enabled: $($ModIds.Count) mod(s) in $WorkshopDir" -ForegroundColor DarkGray
}

function Open-HCIWorkshopModUrls {
    param(
        [string[]]$ModIds,
        [int]$BatchSize = 5,
        [int]$BatchDelaySeconds = 3
    )

    $baseUrl = 'https://reforger.armaplatform.com/workshop'
    $batch = New-Object 'System.Collections.Generic.List[string]'
    $opened = 0

    foreach ($id in ($ModIds | Select-Object -Unique)) {
        [void]$batch.Add("$baseUrl/$id")

        if ($batch.Count -ge $BatchSize) {
            foreach ($url in $batch) { Start-Process $url }
            $opened += $batch.Count
            $batch.Clear()
            if ($opened -lt $ModIds.Count) {
                Start-Sleep -Seconds $BatchDelaySeconds
            }
        }
    }

    if ($batch.Count -gt 0) {
        foreach ($url in $batch) { Start-Process $url }
    }
}

function Get-HCIPlaytestWorkshopModIds {
    param(
        [string[]]$ModIds,
        [string]$SearchRoot = (Get-HCIPlaytestClientAddonsDir)
    )

    $local = [System.Collections.Generic.HashSet[string]]::new(
        [string[]](Get-HCIPlaytestLocalModIds),
        [StringComparer]::OrdinalIgnoreCase
    )
    $workshop = New-Object 'System.Collections.Generic.List[string]'
    foreach ($modId in ($ModIds | Select-Object -Unique)) {
        if ($local.Contains($modId)) { continue }
        [void]$workshop.Add($modId)
    }
    return ,@($workshop)
}

function Assert-HCIPlaytestLocalModsReady {
    param(
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir),
        [string[]]$LocalModIds = (Get-HCIPlaytestLocalModIds)
    )

    $missing = Get-HCIMissingPlaytestModIds -ModIds $LocalModIds -AddonsDir $ServerAddonsDir -ServerAddonsDir $ServerAddonsDir
    if ($missing.Count -eq 0) {
        return
    }

    Write-Host ''
    Write-Host 'Unpublished HCI addons missing from server folder (not Workshop):' -ForegroundColor Red
    foreach ($modId in $missing) {
        Write-Host "  $modId" -ForegroundColor Yellow
    }
    Write-Host 'Run: Install-HCIPlaytestServerProjects (Start-MarigotStormRun does this automatically)' -ForegroundColor Yellow
    throw 'HCI local addons not deployed to server addons folder.'
}

function Sync-HCIPlaytestUnpublishedModsToStore {
    param(
        [string]$DestAddonsDir = (Get-HCIPlaytestClientAddonsDir),
        [string]$SourceAddonsDir = (Get-HCIServerAddonsDir),
        [string[]]$LocalModIds = (Get-HCIPlaytestLocalModIds)
    )

    if (-not (Test-Path -LiteralPath $DestAddonsDir)) {
        New-Item -ItemType Directory -Path $DestAddonsDir -Force | Out-Null
    }

    Write-Host ''
    Write-Host 'Copy unpublished HCI mods from repo snapshot (not Workshop)' -ForegroundColor Cyan
    Write-Host "  From: $SourceAddonsDir"
    Write-Host "  To:   $DestAddonsDir"
    Write-Host ''

    foreach ($modId in $LocalModIds) {
        $source = Find-HCIPlaytestModFolder -ModId $modId -Root $SourceAddonsDir
        if (-not $source) {
            Write-Host "  SKIP not built yet: $modId" -ForegroundColor Yellow
            continue
        }
        $dest = Join-Path $DestAddonsDir $source.Name
        Write-Host "  $($source.Name)" -ForegroundColor DarkGray
        & robocopy $source.FullName $dest /E /Z /R:2 /W:3 /NFL /NDL /NP | Out-Null
        if ($LASTEXITCODE -ge 8) {
            throw "robocopy failed for $($source.Name) exit $LASTEXITCODE"
        }
    }
}

function Get-HCIPlaytestAddonSearchRoots {
    param(
        [string]$ClientAddonsDir = (Get-HCIPlaytestClientAddonsDir),
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    $roots = @(
        $ServerAddonsDir
        $ClientAddonsDir
    )
    $quarantine = Get-HCIPlaytestQuarantineAddonsDir
    if ($quarantine) {
        $roots += $quarantine
    }
    return $roots | Where-Object { $_ } | Select-Object -Unique
}

function Get-HCIMissingPlaytestModIds {
    param(
        [string[]]$ModIds,
        [string]$AddonsDir = (Get-HCIPlaytestClientAddonsDir),
        [string]$ServerAddonsDir = ''
    )

    $roots = Get-HCIPlaytestAddonSearchRoots -ClientAddonsDir $AddonsDir -ServerAddonsDir $(if ($ServerAddonsDir) { $ServerAddonsDir } else { Get-HCIServerAddonsDir })
    $missing = New-Object 'System.Collections.Generic.List[string]'
    foreach ($modId in ($ModIds | Select-Object -Unique)) {
        $found = $false
        foreach ($root in $roots) {
            if (Find-HCIPlaytestModFolder -ModId $modId -Root $root) {
                $found = $true
                break
            }
        }
        if (-not $found) {
            [void]$missing.Add($modId)
        }
    }
    return ,@($missing)
}

function Get-HCIPlaytestLocalModFolderNames {
    param(
        [string]$SearchRoot = (Get-HCIServerAddonsDir),
        [string[]]$LocalModIds = (Get-HCIPlaytestLocalModIds)
    )

    $folders = New-Object 'System.Collections.Generic.List[string]'
    foreach ($root in @($SearchRoot, (Get-HCIPlaytestClientAddonsDir)) | Select-Object -Unique) {
        if (-not (Test-Path -LiteralPath $root)) { continue }
        foreach ($modId in $LocalModIds) {
            $hit = Find-HCIPlaytestModFolder -ModId $modId -Root $root
            if ($hit -and -not $folders.Contains($hit.Name)) {
                [void]$folders.Add($hit.Name)
            }
        }
        if ($folders.Count -ge $LocalModIds.Count) { break }
    }
    return ,@($folders)
}

function Sync-HCIPlaytestLocalModsFromHostShare {
    param(
        [string]$HostAddress,
        [string]$ShareName = 'HCIMods',
        [string]$DestAddonsDir = (Get-HCIPlaytestClientAddonsDir),
        [string[]]$LocalModIds = (Get-HCIPlaytestLocalModIds),
        [string[]]$FolderNames = @()
    )

    if (-not $HostAddress) {
        throw 'HostAddress required for local mod robocopy.'
    }

    $srcRoot = "\\$HostAddress\$ShareName"
    if (-not (Test-Path -LiteralPath $srcRoot)) {
        throw @"
Cannot reach host mod share: $srcRoot

Host must run (Admin): .\scripts\Setup-StormRunTailscale.ps1
Both PCs need Tailscale on the same tailnet.
"@
    }

    if (-not $FolderNames -or $FolderNames.Count -eq 0) {
        $FolderNames = Get-HCIPlaytestLocalModFolderNames -SearchRoot $srcRoot -LocalModIds $LocalModIds
    }

    if ($FolderNames.Count -eq 0) {
        throw "No local HCI mod folders found on host share $srcRoot"
    }

    if (-not (Test-Path -LiteralPath $DestAddonsDir)) {
        New-Item -ItemType Directory -Path $DestAddonsDir -Force | Out-Null
    }

    Write-Host ''
    Write-Host 'Copy unpublished HCI mods from host (Workshop mods download on join)' -ForegroundColor Cyan
    Write-Host "  Host: $srcRoot"
    Write-Host "  Dest: $DestAddonsDir"
    Write-Host ''

    foreach ($folder in $FolderNames) {
        $src = Join-Path $srcRoot $folder
        $dest = Join-Path $DestAddonsDir $folder
        if (-not (Test-Path -LiteralPath $src)) {
            Write-Host "  SKIP missing on host: $folder" -ForegroundColor Yellow
            continue
        }
        Write-Host "  $folder" -ForegroundColor DarkGray
        & robocopy $src $dest /E /Z /R:2 /W:5 /MT:8 /NFL /NDL /NP | Out-Null
        if ($LASTEXITCODE -ge 8) {
            throw "robocopy failed for $folder exit $LASTEXITCODE"
        }
    }

    Write-Host ''
    Write-Host 'Local HCI mods copied.' -ForegroundColor Green
}

function Sync-HCIPlaytestModsForJoin {
    param(
        [string[]]$ModIds,
        [string]$HostAddress = '',
        [string]$ShareName = 'HCIMods',
        [string]$DestAddonsDir = (Get-HCIPlaytestClientAddonsDir),
        [switch]$SkipHostLocalSync,
        [switch]$OpenMissingWorkshopUrls
    )

    if (-not $SkipHostLocalSync) {
        if (-not $HostAddress) {
            try {
                $HostAddress = (Invoke-WebRequest -Uri 'https://hitcorp-intl.com/playtest/stormrun/host.txt' -UseBasicParsing -TimeoutSec 10).Content.Trim()
            }
            catch {
                $HostAddress = $null
            }
        }

        if ($HostAddress) {
            try {
                Sync-HCIPlaytestLocalModsFromHostShare -HostAddress $HostAddress -ShareName $ShareName -DestAddonsDir $DestAddonsDir
            }
            catch {
                Write-Host $_.Exception.Message -ForegroundColor Yellow
                Write-Host 'Continuing - Workshop mods still download when you join with -client.' -ForegroundColor DarkGray
            }
        }
        else {
            Write-Host 'No host Tailscale IP - skipping local mod robocopy.' -ForegroundColor Yellow
            Write-Host 'Install friend pack for unpublished HCI mods, or pass -HostAddress.' -ForegroundColor DarkGray
        }
    }

    $workshopIds = Get-HCIPlaytestWorkshopModIds -ModIds $ModIds
    $missingWorkshop = Get-HCIMissingPlaytestModIds -ModIds $workshopIds -AddonsDir $DestAddonsDir
    $missingLocal = Get-HCIMissingPlaytestModIds -ModIds (Get-HCIPlaytestLocalModIds) -AddonsDir $DestAddonsDir

    if ($missingLocal.Count -gt 0) {
        Write-Host ''
        Write-Host 'Unpublished HCI mods still missing locally:' -ForegroundColor Red
        foreach ($modId in $missingLocal) {
            Write-Host "  $modId" -ForegroundColor Yellow
        }
        Write-Host 'Run friend pack setup or Sync-HCIPlaytestModsForJoin with host online.' -ForegroundColor Yellow
    }

    if ($missingWorkshop.Count -gt 0) {
        Write-Host ''
        Write-Host "$($missingWorkshop.Count) Workshop mod(s) will download when you join via -client (not Direct Connect)." -ForegroundColor Cyan
        if ($OpenMissingWorkshopUrls) {
            Open-HCIWorkshopModUrls -ModIds $missingWorkshop
        }
    }
    else {
        Write-Host ''
        Write-Host 'All Workshop mods already on disk.' -ForegroundColor Green
    }

    return [PSCustomObject]@{
        MissingWorkshop = $missingWorkshop
        MissingLocal    = $missingLocal
    }
}

function Invoke-HCIPlaytestClientWorkshopDownload {
    param(
        [string[]]$ModIds,
        [string]$ModsListPath,
        [string]$AddonsDir = (Get-HCIPlaytestClientAddonsDir),
        [string]$DownloadDir = (Get-HCIPlaytestClientDownloadDir),
        [int]$PollSeconds = 15,
        [int]$TimeoutMinutes = 20,
        [switch]$OpenMissingWorkshopUrls,
        [switch]$ApplyProfile
    )

    $workshopIds = Get-HCIPlaytestWorkshopModIds -ModIds $ModIds
    $missing = Get-HCIMissingPlaytestModIds -ModIds $workshopIds -AddonsDir $AddonsDir
    if ($missing.Count -eq 0) {
        Write-Host 'Workshop mods already present under client addons dir.' -ForegroundColor Green
        return ,@()
    }

    if ($ApplyProfile -and $ModsListPath -and (Test-Path -LiteralPath $ModsListPath)) {
        $applyScript = Join-Path $PSScriptRoot 'Apply-ProfileModList.ps1'
        if (Test-Path -LiteralPath $applyScript) {
            Write-Host 'Applying mod preset to Reforger client profile...' -ForegroundColor DarkGray
            & $applyScript -ModsListPath $ModsListPath -PresetName 'HCI Storm Run' -ClientOnly
        }
    }

    if ($OpenMissingWorkshopUrls) {
        Open-HCIWorkshopModUrls -ModIds $missing
        Write-Host 'Subscribe on each workshop page that opened.' -ForegroundColor Yellow
    }

    $running = Get-Process -Name 'ArmaReforgerSteam' -ErrorAction SilentlyContinue
    if ($running) {
        Write-Host 'Arma Reforger already running - waiting for it to download mods...' -ForegroundColor Yellow
    }
    else {
        $gameExe = Get-HCIReforgerClientExePath
        if (-not $gameExe) {
            throw 'Arma Reforger client not found - install from Steam first.'
        }

        $gameDir = Split-Path -Parent $gameExe
        $allIds = @($ModIds | Select-Object -Unique)
        $argumentList = Format-ReforgerServerArgumentString @(
            '-addonDownloadDir', $DownloadDir,
            '-addonsDir', $AddonsDir,
            '-addons', ($allIds -join ',')
        )

        Write-Host ''
        Write-Host 'Launching Reforger to pull Workshop downloads...' -ForegroundColor Cyan
        Write-Host "  addonsDir: $AddonsDir" -ForegroundColor DarkGray
        Write-Host "  missing:   $($missing.Count)" -ForegroundColor DarkGray
        Write-Host ''

        Start-Process -FilePath $gameExe -ArgumentList $argumentList -WorkingDirectory $gameDir -WindowStyle Normal | Out-Null
    }

    $deadline = (Get-Date).AddMinutes($TimeoutMinutes)
    $lastCount = $missing.Count
    while ((Get-Date) -lt $deadline) {
        Start-Sleep -Seconds $PollSeconds
        $missing = Get-HCIMissingPlaytestModIds -ModIds $workshopIds -AddonsDir $AddonsDir
        if ($missing.Count -eq 0) {
            Write-Host ''
            Write-Host 'All Workshop mods downloaded.' -ForegroundColor Green
            return ,@()
        }
        if ($missing.Count -ne $lastCount) {
            Write-Host "  Still waiting: $($missing.Count) mod(s)..." -ForegroundColor DarkGray
            $lastCount = $missing.Count
        }
    }

    Write-Host ''
    Write-Host "Timed out after $TimeoutMinutes min - $($missing.Count) mod(s) still missing." -ForegroundColor Yellow
    return ,@($missing)
}

function Assert-HCIPlaytestServerModsReady {
    param(
        [string[]]$ModIds,
        [string]$ModsListPath,
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir),
        [switch]$OpenMissingWorkshopUrls
    )

    $missing = Sync-HCIPlaytestServerModFolders -ModIds $ModIds -ServerAddonsDir $ServerAddonsDir
    if ($missing.Count -eq 0) {
        return
    }

    $names = Get-HCIPlaytestModNameMap -ModsListPath $ModsListPath
    Write-Host ''
    Write-Host 'Server blocked - mod folders missing from server addons after sync:' -ForegroundColor Red
    foreach ($modId in $missing) {
        $label = if ($names.ContainsKey($modId)) { $names[$modId] } else { $modId }
        Write-Host "  $modId  $label" -ForegroundColor Yellow
    }
    Write-Host ''
    Write-Host "Target addons dir: $ServerAddonsDir" -ForegroundColor DarkGray
    if ($OpenMissingWorkshopUrls) {
        Write-Host 'Opening workshop pages for missing mod(s)...' -ForegroundColor Yellow
        Open-HCIWorkshopModUrls -ModIds $missing
        Write-Host 'Subscribe each mod, then launch Reforger once with -addonDownloadDir E:\ReforgerAddons' -ForegroundColor Cyan
    }
    else {
        Write-Host 'Fix: .\scripts\Install-MarigotStormRunMods.ps1 -OpenUrls  (storm run extras)' -ForegroundColor Yellow
        Write-Host '     or launch Reforger once with HCI Active preset and wait for Workshop downloads' -ForegroundColor Yellow
    }
    Write-Host 'Then re-run Start-MarigotStormRun.bat' -ForegroundColor Yellow
    throw 'Missing server mod folders - see list above.'
}

function Sync-HCIPlaytestServerDependencyMods {
    $allModIds = Get-HCIPlaytestLaunchModIds
    [void](Sync-HCIPlaytestServerModFolders -ModIds $allModIds)
}

function Get-HCIReforgerServerExePath {
    param([string]$CustomPath)

    if ($CustomPath -and (Test-Path -LiteralPath $CustomPath)) {
        return $CustomPath
    }

    $candidates = @(
        'E:\SteamLibrary\steamapps\common\Arma Reforger Server\ArmaReforgerServer.exe'
        (Join-Path ${env:ProgramFiles(x86)} 'Steam\steamapps\common\Arma Reforger Server\ArmaReforgerServer.exe')
        (Join-Path $env:ProgramFiles 'Steam\steamapps\common\Arma Reforger Server\ArmaReforgerServer.exe')
    )

    foreach ($path in $candidates) {
        if ($path -and (Test-Path -LiteralPath $path)) {
            return $path
        }
    }

    return $null
}

function Get-HCIReforgerClientExePath {
    $candidates = @(
        'E:\SteamLibrary\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe'
        (Join-Path ${env:ProgramFiles(x86)} 'Steam\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe')
        (Join-Path $env:ProgramFiles 'Steam\steamapps\common\Arma Reforger\ArmaReforgerSteam.exe')
    )

    foreach ($path in $candidates) {
        if ($path -and (Test-Path -LiteralPath $path)) {
            return $path
        }
    }

    return $null
}

function Get-HCIReforgerExeVersion {
    param([string]$ExePath)

    if (-not $ExePath -or -not (Test-Path -LiteralPath $ExePath)) {
        return $null
    }

    return (Get-Item -LiteralPath $ExePath).VersionInfo.FileVersion
}

function Sync-HO_RHSRadialMenuCompat {
    param(
        [string]$RepoRoot,
        [string]$ServerVersion,
        [string]$ClientVersion
    )

    $compatDir = Join-Path $RepoRoot 'hci-ops\Scripts\Game\Compat\RHS'
    $templateDir = Join-Path $RepoRoot 'scripts\rhs-compat'
    $target = Join-Path $compatDir 'HO_RHS_RadialMenuCompat.c'
    $legacy = Join-Path $templateDir 'HO_RHS_RadialMenuCompat.legacy.c'
    $modern = Join-Path $templateDir 'HO_RHS_RadialMenuCompat.modern.c'

    $useModern = $false
    if ($ServerVersion -and ([version]$ServerVersion -ge [version]'1.7.0.54')) {
        $useModern = $true
    }

    $source = if ($useModern) { $modern } else { $legacy }
    Copy-Item -LiteralPath $source -Destination $target -Force

    $label = if ($useModern) { 'modern (1.7.0.54+ bool invokers)' } else { 'legacy (server <= 1.7.0.49)' }
    Write-Host "RHS compat patch: $label" -ForegroundColor DarkGray
    if ($ClientVersion -and $ServerVersion -and ([version]$ClientVersion -gt [version]$ServerVersion)) {
        Write-Host "  Client $ClientVersion is newer than server $ServerVersion - update Arma Reforger Server in Steam (Tools) to match before join." -ForegroundColor Yellow
    }

    return $useModern
}

function Update-HCIReforgerServerTool {
    param([string]$ServerExePath)

    $serverDir = if ($ServerExePath) { Split-Path -Parent $ServerExePath } else { $null }
    if (-not $serverDir) {
        $serverExe = Get-HCIReforgerServerExePath
        if (-not $serverExe) {
            Write-Host 'Arma Reforger Server not installed - skip auto-update.' -ForegroundColor Yellow
            return $false
        }
        $serverDir = Split-Path -Parent $serverExe
    }

    $toolsDir = Join-Path (Split-Path -Parent $PSScriptRoot) 'tools\steamcmd'
    $steamCmd = Join-Path $toolsDir 'steamcmd.exe'
    if (-not (Test-Path -LiteralPath $steamCmd)) {
        Write-Host 'Downloading steamcmd for server update ...' -ForegroundColor Cyan
        New-Item -ItemType Directory -Force -Path $toolsDir | Out-Null
        $zip = Join-Path $toolsDir 'steamcmd.zip'
        Invoke-WebRequest -Uri 'https://steamcdn-a.akamaihd.net/client/installer/steamcmd.zip' -OutFile $zip -UseBasicParsing
        Expand-Archive -LiteralPath $zip -DestinationPath $toolsDir -Force
        Remove-Item -LiteralPath $zip -Force -ErrorAction SilentlyContinue
    }

    Write-Host "Updating Arma Reforger Server in: $serverDir" -ForegroundColor Cyan
    $log = Join-Path $toolsDir 'server-update.log'
    $args = @(
        '+@ShutdownOnCallbackAfterUpdates', '1',
        '+force_install_dir', $serverDir,
        '+login', 'anonymous',
        '+app_update', '1874880', 'validate',
        '+quit'
    )

    $proc = Start-Process -FilePath $steamCmd -ArgumentList $args -Wait -PassThru -NoNewWindow -RedirectStandardOutput $log
    if ($proc.ExitCode -ne 0) {
        Write-Host "steamcmd exit $($proc.ExitCode) - check $log" -ForegroundColor Yellow
        return $false
    }

    $newVer = Get-HCIReforgerExeVersion -ExePath (Join-Path $serverDir 'ArmaReforgerServer.exe')
    Write-Host "Arma Reforger Server now: $newVer" -ForegroundColor Green
    return $true
}

function Get-HCIPlaytestLaunchModIds {
    param([string]$ScriptRoot = $PSScriptRoot)

    $modsList = $env:HCI_PLAYTEST_MODS_LIST
    if (-not $modsList) {
        $modsList = Get-HCIPlaytestModsListPath -ScriptRoot $ScriptRoot
    }

    $ids = [ordered]@{}
    Get-Content -LiteralPath $modsList -ErrorAction Stop | ForEach-Object {
        $line = $_.Trim().ToUpper()
        if ($line -match '^[0-9A-F]{16}$') {
            $ids[$line] = $true
        }
    }
    foreach ($modId in Get-HCIPlaytestLocalModIds) {
        $ids[$modId.ToUpper()] = $true
    }
    foreach ($modId in Get-HCIPlaytestServerDependencyModIds) {
        $ids[$modId.ToUpper()] = $true
    }
    return @($ids.Keys)
}

function Get-HCIPlaytestClientAddonsDir {
    return Get-HCIPrimaryAddonsDir
}

function Get-HCIPlaytestStormModShareDir {
    $candidates = @(
        (Get-HCIServerAddonsDir)
        (Get-HCIPlaytestClientAddonsDir)
    ) | Select-Object -Unique

    $best = $null
    $bestCount = -1
    foreach ($dir in $candidates) {
        if (-not (Test-Path -LiteralPath $dir)) { continue }
        $count = (Get-ChildItem -LiteralPath $dir -Directory -ErrorAction SilentlyContinue |
            Where-Object { Test-Path -LiteralPath (Join-Path $_.FullName 'addon.gproj') } |
            Measure-Object).Count
        if ($count -gt $bestCount) {
            $bestCount = $count
            $best = $dir
        }
    }

    if ($best) { return $best }
    return Get-HCIPlaytestClientAddonsDir
}

function Sync-HCIPlaytestFullModMirrorFromHostShare {
    param(
        [string]$HostAddress,
        [string]$ShareName = 'HCIMods',
        [string]$DestAddonsDir = (Get-HCIPlaytestClientAddonsDir)
    )

    if (-not $HostAddress) {
        throw 'HostAddress required.'
    }

    $src = "\\$HostAddress\$ShareName"
    if (-not (Test-Path -LiteralPath $src)) {
        throw @"
Cannot reach host mod share: $src

Host must run as Admin once: .\scripts\Setup-StormRunTailscale.bat
Both PCs need Tailscale on the same tailnet (invite friend in Tailscale admin).
"@
    }

    if (-not (Test-Path -LiteralPath $DestAddonsDir)) {
        New-Item -ItemType Directory -Path $DestAddonsDir -Force | Out-Null
    }

    Write-Host ''
    Write-Host 'Full mod mirror from host SERVER LOADED ADDONS (Tailscale SMB + robocopy)' -ForegroundColor Cyan
    Write-Host "  From: $src"
    Write-Host "  To:   $DestAddonsDir"
    Write-Host ''
    Write-Host 'First run can take 10-40 min depending on link speed.' -ForegroundColor Yellow
    Write-Host ''

    & robocopy $src $DestAddonsDir /MIR /E /Z /R:2 /W:5 /MT:8 /NFL /NDL /NP
    $rc = $LASTEXITCODE
    if ($rc -ge 8) {
        throw "robocopy failed exit $rc"
    }

    Write-Host ''
    Write-Host 'Mod mirror complete.' -ForegroundColor Green
}

function Sync-HCIPlaytestModsFromServerLoadedAddons {
    <#
    Mirror the exact folder the dedicated server loaded (-addonsDir) into the client join folder.
    Checksum join requires byte-identical mod folders, not just the same mod ID list.
    #>
    param(
        [string]$DestAddonsDir,
        [string]$SourceAddonsDir = (Get-HCIServerAddonsDir)
    )

    if (-not (Test-Path -LiteralPath $SourceAddonsDir)) {
        throw "Server loaded addons folder not found: $SourceAddonsDir`nStart the server first."
    }

    if (-not (Test-Path -LiteralPath $DestAddonsDir)) {
        New-Item -ItemType Directory -Path $DestAddonsDir -Force | Out-Null
    }

    $srcResolved = (Resolve-Path -LiteralPath $SourceAddonsDir).Path
    $destResolved = (Resolve-Path -LiteralPath $DestAddonsDir).Path
    if ($srcResolved -eq $destResolved) {
        Write-Host "Client addons = server loaded folder (no copy needed)." -ForegroundColor DarkGray
        Write-Host "  $srcResolved" -ForegroundColor DarkGray
        return
    }

    Write-Host ''
    Write-Host 'Mirroring SERVER LOADED ADDONS -> client join folder (robocopy)...' -ForegroundColor Cyan
    Write-Host "  From: $srcResolved"
    Write-Host "  To:   $destResolved"
    Write-Host ''

    & robocopy $srcResolved $destResolved /MIR /E /Z /R:2 /W:5 /MT:8 /NFL /NDL /NP
    $rc = $LASTEXITCODE
    if ($rc -ge 8) {
        throw "Mod mirror failed (robocopy exit $rc)"
    }

    Write-Host ''
    Write-Host 'Server addon mirror complete.' -ForegroundColor Green
}

function Get-HCIPlaytestClientDownloadDir {
    return (Get-HCIAddonsPathsConfig).DownloadDir
}

function Get-HCIPlaytestHostJoinPaths {
    return [ordered]@{
        AddonsDir   = (Get-HCIPrimaryAddonsDir)
        DownloadDir = (Get-HCIPlaytestClientDownloadDir)
    }
}

function Get-HCIPlaytestNeverLoadModIds {
    param([string]$ScriptRoot = $PSScriptRoot)

    $repoRoot = Split-Path -Parent $ScriptRoot
    $neverLoadPath = Join-Path $repoRoot 'presets\mods.never-load.txt'
    $ids = [System.Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
    if (-not (Test-Path -LiteralPath $neverLoadPath)) {
        return $ids
    }

    foreach ($line in Get-Content -LiteralPath $neverLoadPath) {
        $trimmed = $line.Trim()
        if ($trimmed -match '^([0-9A-Fa-f]{16})') {
            [void]$ids.Add($Matches[1].ToUpperInvariant())
        }
    }
    return $ids
}

function Get-HCIPlaytestAddonJunctionLinkPaths {
    $docs = Join-Path $env:USERPROFILE 'Documents\My Games'
    return @(
        (Join-Path $docs 'ArmaReforger\addons')
        (Join-Path $docs 'ArmaReforgerWorkbench\addons')
        (Join-Path $docs 'ArmaReforgerServer\addons')
        (Join-Path $docs 'ArmaReforgerServer\profile\addons')
        (Join-Path $docs 'ArmaReforgerServer-HCIOpsB\addons')
        (Join-Path $docs 'ArmaReforgerServer-HCIModDownload\addons')
    ) | ForEach-Object { $_.TrimEnd('\') } | Select-Object -Unique
}

function Get-HCIOrphanAddonStorePaths {
    param([string]$PrimaryAddonsDir = (Get-HCIPrimaryAddonsDir))

    $primaryResolved = (Resolve-Path -LiteralPath $PrimaryAddonsDir).Path
    $orphans = New-Object 'System.Collections.Generic.List[string]'
    foreach ($linkPath in Get-HCIPlaytestAddonJunctionLinkPaths) {
        if (-not (Test-Path -LiteralPath $linkPath)) { continue }
        $item = Get-Item -LiteralPath $linkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { continue }
        $resolved = (Resolve-Path -LiteralPath $linkPath).Path
        if ($resolved -eq $primaryResolved) { continue }
        if (-not $resolved) { continue }
        [void]$orphans.Add($resolved)
    }
    return $orphans.ToArray()
}

function Get-HCIAddonFolderModId {
    param(
        [string]$FolderPath,
        [string]$FolderName = (Split-Path -Leaf $FolderPath)
    )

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

function Merge-HCIOrphanAddonStoreIntoPrimary {
    param(
        [string]$OrphanDir,
        [string]$PrimaryDir = (Get-HCIPrimaryAddonsDir),
        [string]$QuarantineDir = (Get-HCIPlaytestQuarantineAddonsDir)
    )

    if (-not $OrphanDir -or -not $OrphanDir.Trim()) { return 0 }
    if (-not (Test-Path -LiteralPath $OrphanDir)) { return 0 }
    $orphanResolved = (Resolve-Path -LiteralPath $OrphanDir).Path
    $primaryResolved = (Resolve-Path -LiteralPath $PrimaryDir).Path
    if ($orphanResolved -eq $primaryResolved) { return 0 }

    $neverLoad = Get-HCIPlaytestNeverLoadModIds
    $primaryNames = @{}
    Get-ChildItem -LiteralPath $primaryResolved -Directory -ErrorAction SilentlyContinue |
        ForEach-Object { $primaryNames[$_.Name] = $true }

    $moved = 0
    foreach ($folder in Get-ChildItem -LiteralPath $orphanResolved -Directory -ErrorAction SilentlyContinue) {
        if ($primaryNames.ContainsKey($folder.Name)) { continue }

        $modId = Get-HCIAddonFolderModId -FolderPath $folder.FullName -FolderName $folder.Name
        $destRoot = if ($modId -and $neverLoad.Contains($modId) -and $QuarantineDir) {
            $QuarantineDir
        }
        else {
            $primaryResolved
        }

        if (-not (Test-Path -LiteralPath $destRoot)) {
            New-Item -ItemType Directory -Path $destRoot -Force | Out-Null
        }

        $destPath = Join-Path $destRoot $folder.Name
        if (Test-Path -LiteralPath $destPath) { continue }

        Move-Item -LiteralPath $folder.FullName -Destination $destPath
        Write-Host "  Merged: $($folder.Name) ($orphanResolved -> $destRoot)" -ForegroundColor Yellow
        $moved++
    }
    return $moved
}

function Ensure-HCIAddonDirectoryJunction {
    param(
        [string]$LinkPath,
        [string]$TargetPath,
        [string]$Label = ''
    )

    $targetResolved = (Resolve-Path -LiteralPath $TargetPath).Path
    if (Test-Path -LiteralPath $LinkPath) {
        $item = Get-Item -LiteralPath $LinkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            $existing = $item.Target
            if ($existing -is [string[]]) { $existing = $existing[0] }
            if ($existing -and $existing.Trim() -and (Test-Path -LiteralPath $existing)) {
                $existingResolved = (Resolve-Path -LiteralPath $existing).Path
                if ($existingResolved -eq $targetResolved) {
                    if ($Label) {
                        Write-Host "  $Label`: already linked" -ForegroundColor DarkGray
                    }
                    return
                }
            }
            Remove-Item -LiteralPath $LinkPath -Force
        }
        else {
            if ($Label) {
                Write-Host "  Removing duplicate store: $LinkPath" -ForegroundColor Yellow
            }
            Remove-Item -LiteralPath $LinkPath -Recurse -Force
        }
    }

    $parent = Split-Path -Parent $LinkPath
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }
    New-Item -ItemType Junction -Path $LinkPath -Target $targetResolved -Force | Out-Null
    if ($Label) {
        Write-Host "  $Label`: linked -> $targetResolved" -ForegroundColor Green
    }
}

function Ensure-HCIAddonStoreJunctions {
    param(
        [string]$PrimaryAddonsDir = (Get-HCIPrimaryAddonsDir),
        [switch]$MergeOrphans
    )

    if (-not (Test-Path -LiteralPath $PrimaryAddonsDir)) {
        New-Item -ItemType Directory -Path $PrimaryAddonsDir -Force | Out-Null
    }
    $primaryResolved = (Resolve-Path -LiteralPath $PrimaryAddonsDir).Path

    if ($MergeOrphans) {
        foreach ($orphan in Get-HCIOrphanAddonStorePaths -PrimaryAddonsDir $primaryResolved) {
            [void](Merge-HCIOrphanAddonStoreIntoPrimary -OrphanDir $orphan -PrimaryDir $primaryResolved)
        }
    }

    foreach ($linkPath in Get-HCIPlaytestAddonJunctionLinkPaths) {
        if ((Resolve-HCIAddonsDirPath -Path $linkPath) -eq $primaryResolved) {
            continue
        }
        $label = Split-Path (Split-Path $linkPath -Parent) -Leaf
        Ensure-HCIAddonDirectoryJunction -LinkPath $linkPath -TargetPath $primaryResolved -Label $label
    }
}

function Consolidate-HCIAddonStores {
    param(
        [switch]$ClearCache,
        [switch]$SkipMerge
    )

    $primary = Get-HCIPrimaryAddonsDir
    $cfg = Get-HCIAddonsPathsConfig

    Write-Host ''
    Write-Host 'Consolidating Reforger addon stores -> E:' -ForegroundColor Cyan
    Write-Host "  Primary: $($cfg.PrimaryAddonsDir)" -ForegroundColor DarkGray
    Write-Host "  Download: $($cfg.DownloadDir)" -ForegroundColor DarkGray

    Ensure-HCIAddonStoreJunctions -PrimaryAddonsDir $primary -MergeOrphans:(-not $SkipMerge)

    if ($ClearCache) {
        Write-Host ''
        Write-Host 'Clearing resourceDatabase cache ...' -ForegroundColor Cyan
        foreach ($profileDir in @(
            (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile')
            (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\profile')
            (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer\profile')
            (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer-HCIOpsB\profile')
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

    Write-Host ''
    Write-Host 'Addon store layout:' -ForegroundColor Cyan
    foreach ($linkPath in Get-HCIPlaytestAddonJunctionLinkPaths) {
        if (-not (Test-Path -LiteralPath $linkPath)) {
            Write-Host "  (missing) $linkPath" -ForegroundColor DarkGray
            continue
        }
        $item = Get-Item -LiteralPath $linkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            $target = ($item | Select-Object -ExpandProperty Target) -join '; '
            $ok = ($target -replace '\\$','') -eq ($primary -replace '\\$','')
            $color = if ($ok) { 'Green' } else { 'Red' }
            Write-Host "  $linkPath -> $target" -ForegroundColor $color
        }
        else {
            Write-Host "  $linkPath (still a real folder - re-run with -MergeOrphans)" -ForegroundColor Red
        }
    }

    $count = (Get-ChildItem -LiteralPath $primary -Directory -ErrorAction SilentlyContinue | Measure-Object).Count
    Write-Host ''
    Write-Host "Primary store: $count mod folder(s) at $primary" -ForegroundColor Green
}

function Get-HCIPlaytestClientAddonsMirrorDestinations {
    param(
        [string]$SourceAddonsDir = (Get-HCIServerAddonsDir)
    )

    $src = (Resolve-Path -LiteralPath $SourceAddonsDir).Path
    $cfg = Get-HCIAddonsPathsConfig
    $dests = @(
        $cfg.PrimaryAddonsDir
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforger\addons')
        'E:\ReforgerAddons\addons'
    ) | Where-Object { $_ } |
        ForEach-Object { $_.TrimEnd('\') } |
        Select-Object -Unique |
        Where-Object { (Resolve-HCIAddonsDirPath -Path $_) -ne $src }

    return @($dests)
}

function Mirror-HCIPlaytestServerAddonsToClient {
    <#
    Byte-identical copy of the dedicated server -addonsDir into every client search path.
    Junctions alone are not enough: Documents\ArmaReforger\addons often holds stale workshop copies.
    #>
    param(
        [string]$SourceAddonsDir = (Get-HCIServerAddonsDir)
    )

    if (-not (Test-Path -LiteralPath $SourceAddonsDir)) {
        throw "Server addons folder not found: $SourceAddonsDir`nStart the server first."
    }

    $src = (Resolve-Path -LiteralPath $SourceAddonsDir).Path
    $dests = @(Get-HCIPlaytestClientAddonsMirrorDestinations -SourceAddonsDir $src)
    if ($dests.Count -eq 0) {
        Write-Host "Client addons already same path as server (no robocopy needed): $src" -ForegroundColor DarkGray
        return
    }

    Write-Host ''
    Write-Host 'Robocopy /MIR: server addons -> client paths (byte-identical join)' -ForegroundColor Cyan
    Write-Host "  From: $src" -ForegroundColor Green
    $modCount = (Get-ChildItem -LiteralPath $src -Directory -ErrorAction SilentlyContinue | Measure-Object).Count
    Write-Host "  $modCount mod folder(s)" -ForegroundColor DarkGray

    foreach ($dest in $dests) {
        if (Test-Path -LiteralPath $dest) {
            $item = Get-Item -LiteralPath $dest -Force
            if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
                cmd /c "rmdir `"$dest`"" 2>$null | Out-Null
            }
        }
        else {
            $parent = Split-Path -Parent $dest
            if (-not (Test-Path -LiteralPath $parent)) {
                New-Item -ItemType Directory -Path $parent -Force | Out-Null
            }
            New-Item -ItemType Directory -Path $dest -Force | Out-Null
        }

        Write-Host "  -> $dest" -ForegroundColor Cyan
        & robocopy $src $dest /MIR /E /Z /R:1 /W:3 /MT:8 /NFL /NDL /NP
        if ($LASTEXITCODE -ge 8) {
            throw "robocopy /MIR failed ($dest) exit $LASTEXITCODE"
        }
    }

    Write-Host '  Server addon mirror complete.' -ForegroundColor Green
}

function Ensure-HCIPlaytestClientAddonsJunction {
    param(
        [string]$TargetAddonsDir = (Get-HCIServerAddonsDir)
    )

    Mirror-HCIPlaytestServerAddonsToClient -SourceAddonsDir $TargetAddonsDir
}

function Get-HCIPlaytestProjectLinks {
    param([string]$RepoRoot)

    return @(
        @{
            Folder = 'HCIIslandUtilities_7B4E2A1C9D6F8035'
            Title  = 'HCI Island Utilities'
            Path   = Join-Path $RepoRoot 'hci-island-utilities'
        },
        @{
            Folder = 'HCIOps_5F2C8A1D9E6B4730'
            Title  = 'HCI Ops'
            Path   = Join-Path $RepoRoot 'hci-ops'
        },
        @{
            Folder = 'HCIFactions_9A7C4D1E3B5F6208'
            Title  = 'HCI Factions'
            Path   = Join-Path $RepoRoot 'hci-factions'
        },
        @{
            Folder = 'HCIPatches_C8F5A3E2B6D47910'
            Title  = 'HCI Patches'
            Path   = Join-Path $RepoRoot 'hci-patches'
        },
        @{
            Folder = 'HCIDutyShirt_9A7C4D1E00001008'
            Title  = 'HCI Duty Shirt'
            Path   = Join-Path $RepoRoot 'hci-duty-shirt'
        },
        @{
            Folder = 'FMShop_66FD0AE74CD5162D'
            Title  = 'FM Shop (HCI temp fork)'
            Path   = Join-Path $RepoRoot 'hci-fmshop-fix'
        },
        @{
            Folder = 'HCIPlaytestFix_7F3A9B2E4C81D5F0'
            Title  = 'HCI Playtest Fix'
            Path   = Join-Path $RepoRoot 'hci-playtest-fix'
        }
    )
}

function Ensure-HCIProjectJunction {
    param(
        [string]$LinkPath,
        [string]$TargetPath,
        [string]$Title
    )

    if (-not (Test-Path -LiteralPath $TargetPath)) {
        throw "Project folder not found for ${Title}: $TargetPath"
    }

    $targetResolved = (Resolve-Path -LiteralPath $TargetPath).Path

    if (Test-Path -LiteralPath $LinkPath) {
        $item = Get-Item -LiteralPath $LinkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            $existingTarget = $item.Target
            if ($existingTarget -is [string[]]) {
                $existingTarget = $existingTarget[0]
            }
            if ($existingTarget -eq $targetResolved) {
                Write-Host "  Linked: $Title (already correct)" -ForegroundColor DarkGray
                return
            }

            Write-Host "  Re-linking $Title ..." -ForegroundColor Yellow
            Remove-Item -LiteralPath $LinkPath -Force
        }
        else {
            throw "Cannot create junction - path exists and is not a link: $LinkPath"
        }
    }

    $parent = Split-Path -Parent $LinkPath
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }

    New-Item -ItemType Junction -Path $LinkPath -Target $targetResolved -Force | Out-Null
    Write-Host "  Linked: $Title" -ForegroundColor Green
}

function Get-HCIPlaytestJunctionDirs {
    return @(
        (Get-HCIPrimaryAddonsDir)
    ) + (Get-HCIPlaytestAddonJunctionLinkPaths | Where-Object { Test-Path -LiteralPath $_ }) |
        ForEach-Object { $_.TrimEnd('\') } |
        Select-Object -Unique
}

function Remove-HCIPlaytestProjectJunctions {
    param([string]$RepoRoot)

    Write-Host ''
    Write-Host 'Removing repo junctions so Workshop downloads can install ...' -ForegroundColor Cyan

    $removed = 0
  foreach ($addonsDir in Get-HCIPlaytestJunctionDirs) {
    foreach ($project in Get-HCIPlaytestProjectLinks -RepoRoot $RepoRoot) {
      $linkPath = Join-Path $addonsDir $project.Folder
      if (-not (Test-Path -LiteralPath $linkPath)) {
        continue
      }

      $item = Get-Item -LiteralPath $linkPath -Force
      if (($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -eq 0) {
        Write-Host "  Keep (real folder): $linkPath" -ForegroundColor DarkGray
        continue
      }

      Remove-Item -LiteralPath $linkPath -Force -ErrorAction SilentlyContinue
      if (Test-Path -LiteralPath $linkPath) {
        cmd /c "rmdir `"$linkPath`"" | Out-Null
      }
      if (Test-Path -LiteralPath $linkPath) {
        Write-Host "  Failed to remove junction: $linkPath" -ForegroundColor Red
        continue
      }

      Write-Host "  Removed junction: $($project.Title) ($addonsDir)" -ForegroundColor Yellow
      $removed++
    }
  }

  if ($removed -eq 0) {
    Write-Host '  No HCI repo junctions found (already using Workshop folders or not linked).' -ForegroundColor DarkGray
  }
}

# Local ServerData version pins (match Workshop so clients join cleanly).
$script:HCILocalPlaytestModVersions = @{
    '7B4E2A1C9D6F8035' = '0.1.0'
    '5F2C8A1D9E6B4730' = '1.0.2'
    '8F3C91D4A6B27E50' = '0.0.1'
    '9A7C4D1F3B5F6208' = '0.0.1'
    'C8F5A3E2B6D47910' = '0.0.1'
    '66FD0AE74CD5162D' = '1.0.11'
    '7F3A9B2E4C81D5F0' = '0.0.1'
}

function Get-HCILocalPlaytestModVersions {
    return $script:HCILocalPlaytestModVersions
}

function Write-HCILocalModServerData {
    param(
        [string]$FolderPath,
        [string]$ModId,
        [string]$Name,
        [string]$Version
    )

    if (-not (Test-Path -LiteralPath $FolderPath)) {
        return
    }

    $payload = [ordered]@{
        id       = $ModId
        name     = $Name
        revision = [ordered]@{
            version      = $Version
            gameVersion  = ''
            changelog    = ''
            corrupted    = $false
            dependencies = @()
            scenarios    = @()
            env          = 7
        }
    }
    $json = $payload | ConvertTo-Json -Depth 5 -Compress
    Set-Content -LiteralPath (Join-Path $FolderPath 'ServerData.json') -Value $json -Encoding UTF8
}

function Remove-HCIWorkshopPublishArtifacts {
    param([string]$FolderPath)

    if (-not (Test-Path -LiteralPath $FolderPath)) {
        return
    }

    Get-ChildItem -LiteralPath $FolderPath -File -ErrorAction SilentlyContinue |
        Where-Object { $_.Name -match '^(data\.pak|meta|ServerData\.json|.*_manifest\.json)$' } |
        ForEach-Object { Remove-Item -LiteralPath $_.FullName -Force }
}

function Remove-HCIProjectPathIfJunction {
    param([string]$Path)

    if (-not (Test-Path -LiteralPath $Path)) {
        return
    }

    $item = Get-Item -LiteralPath $Path -Force
    if (($item.Attributes -band [IO.FileAttributes]::ReparsePoint) -eq 0) {
        return
    }

    Write-Host "  Removing server junction: $Path" -ForegroundColor Yellow
    cmd /c "rmdir `"$Path`"" 2>$null | Out-Null
    if (Test-Path -LiteralPath $Path) {
        Remove-Item -LiteralPath $Path -Force -Recurse -Confirm:$false
    }
}

function Remove-HCIFactionsServerDeployArtifacts {
    param([string]$DestPath)

    # src/dob-extract US EntityCatalog is Workbench reference only (dOb parent prefab WIP).
    # Without unique .meta GUIDs it aliases vanilla {5F7EC52FC40A03E2} InventoryItems catalog.
    # Server does not need these confs (HF gov uses live dOb workshop prefabs + HF_* catalogs).
    $catalogRoot = Join-Path $DestPath 'src\dob-extract\Configs\EntityCatalog'
    if (-not (Test-Path -LiteralPath $catalogRoot)) {
        return
    }

    Remove-Item -LiteralPath $catalogRoot -Recurse -Force
    Write-Host '  HCI Factions: omitted src/dob-extract/Configs/EntityCatalog (server-safe deploy)' -ForegroundColor DarkGray

    if ($env:HCI_KEEP_FULL_FACTIONS_RDB -eq '1') {
        Write-Host '  HCI Factions: keeping full resourceDatabase.rdb (spawn prefab replication)' -ForegroundColor DarkGray
        return
    }

    Invoke-HCIFactionsServerRdbStrip -DestPath $DestPath
}

function Invoke-HCIFactionsServerRdbStrip {
    param([string]$DestPath)

    $scriptPath = Join-Path $PSScriptRoot 'Build-HCIFactionsServerRdb.py'
    if (-not (Test-Path -LiteralPath $scriptPath)) {
        Write-Host '  HCI Factions: server rdb strip script missing; catalog paths may still be in rdb' -ForegroundColor Yellow
        return
    }

    $srcRdb = Join-Path $DestPath 'resourceDatabase.rdb'
    if (-not (Test-Path -LiteralPath $srcRdb)) {
        return
    }

    $tmpRdb = Join-Path $DestPath 'resourceDatabase.server.rdb'
    & python $scriptPath $srcRdb $tmpRdb
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $tmpRdb)) {
        Write-Host '  HCI Factions: server rdb strip failed; using workbench rdb' -ForegroundColor Yellow
        return
    }

    Move-Item -LiteralPath $tmpRdb -Destination $srcRdb -Force
    Write-Host '  HCI Factions: stripped dob-extract EntityCatalog from resourceDatabase.rdb' -ForegroundColor DarkGray
}

function Sync-HCIFMShopForkAssets {
    param(
        [string]$DestPath,
        [string]$ModId = '66FD0AE74CD5162D'
    )

    if (-not (Test-Path -LiteralPath $DestPath)) {
        return
    }

    $roots = @(
        (Get-HCIPlaytestClientAddonsDir)
        (Get-HCIServerAddonsDir)
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\addons')
    ) | Select-Object -Unique

    $workshopSource = $null
    foreach ($root in $roots) {
        $candidate = Find-HCIPlaytestModFolder -ModId $ModId -Root $root
        if (-not $candidate) {
            continue
        }
        $pakPath = Join-Path $candidate.FullName 'data.pak'
        if ((Test-Path -LiteralPath $pakPath) -and ($candidate.FullName -ne (Resolve-Path -LiteralPath $DestPath).Path)) {
            $workshopSource = $candidate.FullName
            break
        }
    }

    if (-not $workshopSource) {
        Write-Host '  FM Shop fork: no workshop data.pak found to copy Assets from (install FM Shop once).' -ForegroundColor Yellow
        return
    }

    foreach ($rel in @('data.pak', 'Assets', 'resourceDatabase.rdb')) {
        $src = Join-Path $workshopSource $rel
        $dst = Join-Path $DestPath $rel
        if (-not (Test-Path -LiteralPath $src)) {
            continue
        }
        Copy-Item -LiteralPath $src -Destination $dst -Force
        Write-Host "  FM Shop fork: copied $rel from workshop" -ForegroundColor DarkGray
    }
}

function Copy-HCIPlaytestProjectSnapshot {
    param(
        [string]$SourcePath,
        [string]$DestPath,
        [string]$Title
    )

    if (-not (Test-Path -LiteralPath $SourcePath)) {
        throw "Project folder not found for ${Title}: $SourcePath"
    }

    Remove-HCIProjectPathIfJunction -Path $DestPath
    Remove-HCIWorkshopPublishArtifacts -FolderPath $SourcePath
    Remove-HCIWorkshopPublishArtifacts -FolderPath $DestPath

    $destParent = Split-Path -Parent $DestPath
    if (-not (Test-Path -LiteralPath $destParent)) {
        New-Item -ItemType Directory -Path $destParent -Force | Out-Null
    }

    $null = robocopy $SourcePath $DestPath /E /XD temp .git meta `
        /XF data.pak ServerData.json *_manifest.json `
        /NFL /NDL /NJH /NJS /nc /ns /np
    if ($LASTEXITCODE -ge 8) {
        throw "robocopy failed for $Title exit $LASTEXITCODE"
    }

    foreach ($staleName in @('HO_RHS_RadialMenuCompat.modern.c', 'HO_RHS_RadialMenuCompat.legacy.c')) {
        $stalePath = Join-Path $DestPath "Scripts\Game\Compat\RHS\$staleName"
        if (Test-Path -LiteralPath $stalePath) {
            Remove-Item -LiteralPath $stalePath -Force
        }
    }

    if ($Title -eq 'HCI Factions') {
        Remove-HCIFactionsServerDeployArtifacts -DestPath $DestPath
    }

    if ($Title -eq 'HCI Ops') {
        foreach ($staleRel in @(
            'Scripts\Game\Respawn\Logic\Modded\SCR_MenuSpawnLogic_HOBPlaytest.c'
            'Scripts\Game\GameMode\Managers\HOB_SpawnTestCivBootstrapComponent.c'
        )) {
            $stalePath = Join-Path $DestPath $staleRel
            if (Test-Path -LiteralPath $stalePath) {
                Remove-Item -LiteralPath $stalePath -Force
            }
        }

        $patchScript = Join-Path $PSScriptRoot 'Patch-HCIOpsVehicleRdb.py'
        if (Test-Path -LiteralPath $patchScript) {
            $rdbPath = Join-Path $DestPath 'resourceDatabase.rdb'
            if (Test-Path -LiteralPath $rdbPath) {
                & python $patchScript $rdbPath
            }
        }
    }

    if ($DestPath -match '_([0-9A-F]{16})$') {
        $modId = $Matches[1].ToUpperInvariant()
        $versions = Get-HCILocalPlaytestModVersions
        if ($versions.ContainsKey($modId)) {
            Write-HCILocalModServerData -FolderPath $DestPath -ModId $modId -Name $Title -Version $versions[$modId]
        }
    }

    Write-Host "  Copied: $Title" -ForegroundColor Green
}

function Install-HCIPlaytestServerProjects {
    param([string]$RepoRoot)

    $serverVer = Get-HCIReforgerExeVersion -ExePath (Get-HCIReforgerServerExePath)
    $clientVer = Get-HCIReforgerExeVersion -ExePath (Get-HCIReforgerClientExePath)
    [void](Sync-HO_RHSRadialMenuCompat -RepoRoot $RepoRoot -ServerVersion $serverVer -ClientVersion $clientVer)

    Write-Host ''
    Write-Host 'Copying repo mission addons into dedicated server folder (not junctions) ...' -ForegroundColor Cyan

    $serverAddonsDir = Get-HCIServerAddonsDir
    if (-not (Test-Path -LiteralPath $serverAddonsDir)) {
        New-Item -ItemType Directory -Path $serverAddonsDir -Force | Out-Null
    }

    foreach ($project in Get-HCIPlaytestProjectLinks -RepoRoot $RepoRoot) {
        $destPath = Join-Path $serverAddonsDir $project.Folder
        Copy-HCIPlaytestProjectSnapshot -SourcePath $project.Path -DestPath $destPath -Title $project.Title
        if ($project.Folder -eq 'FMShop_66FD0AE74CD5162D') {
            Sync-HCIFMShopForkAssets -DestPath $destPath
        }
    }

    Sync-HCIPlaytestServerDependencyMods

    Write-Host "  Server addons: $serverAddonsDir" -ForegroundColor DarkGray
}

function Get-HCILanIPv4 {
    $hits = @(
        Get-NetIPConfiguration -ErrorAction SilentlyContinue |
            Where-Object {
                $_.IPv4DefaultGateway -and
                $_.NetAdapter.Status -eq 'Up' -and
                $_.IPv4Address -and
                $_.IPv4Address.IPAddress -notlike '169.254.*'
            } |
            ForEach-Object { $_.IPv4Address.IPAddress }
    )

    if ($hits.Count -gt 0) {
        return $hits[0]
    }

    return '127.0.0.1'
}

function Get-HCIPlaytestConnectTargets {
    param([string]$PublicAddress = '')

    $lanIp = Get-HCILanIPv4
    $targets = @('127.0.0.1')

    if ($lanIp -and $lanIp -ne '127.0.0.1') {
        $targets += $lanIp
    }
    if ($PublicAddress -and $PublicAddress -ne $lanIp -and $PublicAddress -ne '127.0.0.1') {
        $targets += $PublicAddress
    }

    $unique = New-Object 'System.Collections.Generic.List[string]'
    foreach ($ip in $targets) {
        if ($ip -and -not $unique.Contains($ip)) {
            [void]$unique.Add($ip)
        }
    }

    return $unique.ToArray()
}

function Write-HCIPlaytestConnectCard {
    param(
        [string]$PublicAddress = '',
        [string]$GeneratedDir = '',
        [int]$Port = 0,
        [string]$JoinScript = '.\scripts\Join-HCIPlaytestClient.ps1'
    )

    if ($Port -le 0) {
        $Port = $script:HCIPlaytestPort
    }

    $targets = Get-HCIPlaytestConnectTargets -PublicAddress $PublicAddress

    $lines = @(
        'HCI Ops playtest — join info',
        '==========================',
        '',
        'HOST (this PC):',
        "  1. $JoinScript",
        '  2. First to connect gets GAME_MASTER automatically (join before friend)',
        '  3. Numpad 8 possess | 9 spawn PMC facilities | Home = debug menu',
        '  (Do NOT use in-game Direct Connect on the host PC.)',
        '',
        'FRIEND (remote):',
        '  Direct Connect does NOT work (SERVER_NOT_FOUND) — server is not on Bohemia lobby.',
        '  Friend must install the friend RAR, then run:',
        '    Join-HCIFriendClient.bat YOUR_PUBLIC_IP',
        '  Password in-game: hci424',
        '  Spawn: PMC Base (Worthy Islands)',
        '',
        'WEBSITE (analyst desk — no local ports to remember):'
    )

    $site = Get-HCISitePublicUrls -RepoRoot (Get-HCIPlaytestRepoRoot -ScriptRoot $PSScriptRoot)
    $lines += @(
        "  Hub:      $($site.hub)",
        "  Desk:     $($site.desk)",
        "  Finance:  $($site.finance)",
        "  Drone:    $($site.drone)",
        "  Radio:    $($site.radio)",
        '',
        'NETWORK:'
    )

    $lines += @(
        "  Router: forward UDP $Port to this PC.",
        '  Or use Tailscale (see .\scripts\Setup-HCIPlaytestTunnel.ps1) and send friend your Tailscale IP.',
        '',
        'Addresses for reference (host uses join script, not these):'
    )

    foreach ($ip in $targets) {
        $lines += "  $ip`:$Port"
    }

    $lines += ''
    $lines += 'First friend join may download Workshop mods (15-30 min).'

    Write-Host ''
    Write-Host ('=' * 60) -ForegroundColor Green
    foreach ($line in $lines) {
        if ($line -eq 'HCI Ops playtest — join info') {
            Write-Host $line -ForegroundColor Green
        }
        elseif ($line -like 'Direct Connect*' -or $line -like 'Password:*') {
            Write-Host $line -ForegroundColor Yellow
        }
        else {
            Write-Host $line
        }
    }
    Write-Host ('=' * 60) -ForegroundColor Green
    Write-Host ''
    Write-Host 'Send the block above to your friend (Discord is fine).' -ForegroundColor Cyan

    if ($GeneratedDir) {
        if (-not (Test-Path -LiteralPath $GeneratedDir)) {
            New-Item -ItemType Directory -Path $GeneratedDir -Force | Out-Null
        }
        $outPath = Join-Path $GeneratedDir 'playtest-connect.txt'
        $lines | Set-Content -LiteralPath $outPath -Encoding UTF8
        Write-Host "Saved: $outPath" -ForegroundColor DarkGray
    }
}

function Get-HCIPlaytestAmbientQuarantineModIds {
    # Playtest: Renegades only — Ambient Civilians restored (rev 11 preset).
    return @('6953225C8BFB487C')
}

function Restore-HCIPlaytestAmbientModsFromQuarantine {
    param(
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    $quarantineRoot = Join-Path (Split-Path -Parent $ServerAddonsDir) '_quarantine-playtest'
    if (-not (Test-Path -LiteralPath $quarantineRoot)) { return }

    Get-ChildItem -LiteralPath $quarantineRoot -Directory -ErrorAction SilentlyContinue | ForEach-Object {
        $dest = Join-Path $ServerAddonsDir $_.Name
        if (Test-Path -LiteralPath $dest) { return }
        Move-Item -LiteralPath $_.FullName -Destination $dest -Force
        Write-Host "  Restored from quarantine: $($_.Name)" -ForegroundColor DarkGray
    }
}

function Quarantine-HCIPlaytestAmbientMods {
    <#
    AmbientCivilians auto-starts 48 zones and freezes the server ~3 min after client connect.
    Mission m_bCiviliansEnabled 0 is ignored; gproj deps also pull it in — move folders off addonsDir.
    #>
    param(
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    $quarantineRoot = Join-Path (Split-Path -Parent $ServerAddonsDir) '_quarantine-playtest'
    if (-not (Test-Path -LiteralPath $quarantineRoot)) {
        New-Item -ItemType Directory -Path $quarantineRoot -Force | Out-Null
    }

    $modIds = Get-HCIPlaytestAmbientQuarantineModIds
    foreach ($modId in $modIds) {
        $hit = Find-HCIPlaytestModFolder -ModId $modId -Root $ServerAddonsDir
        if (-not $hit) { continue }
        $dest = Join-Path $quarantineRoot $hit.Name
        if (Test-Path -LiteralPath $dest) {
            Remove-Item -LiteralPath $dest -Recurse -Force -ErrorAction SilentlyContinue
        }
        Move-Item -LiteralPath $hit.FullName -Destination $dest -Force
        Write-Host "  Quarantined: $($hit.Name)" -ForegroundColor Yellow
    }
}

function Get-HCIPlaytestExtraAddonsQuarantineDir {
    param(
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    return Join-Path (Split-Path -Parent $ServerAddonsDir) '_quarantine-playtest-extra'
}

function Sync-HCIPlaytestServerAddonsToModList {
    param(
        [string[]]$ModIds,
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    if (-not (Test-Path -LiteralPath $ServerAddonsDir)) {
        throw "Server addons folder not found: $ServerAddonsDir"
    }

    $allowed = @{}
    foreach ($modId in ($ModIds | Select-Object -Unique)) {
        if ($modId -match '^[0-9A-F]{16}$') {
            $allowed[$modId.ToUpperInvariant()] = $true
        }
    }

    $quarantineRoot = Get-HCIPlaytestExtraAddonsQuarantineDir -ServerAddonsDir $ServerAddonsDir
    if (-not (Test-Path -LiteralPath $quarantineRoot)) {
        New-Item -ItemType Directory -Path $quarantineRoot -Force | Out-Null
    }

    $quarantined = 0
    foreach ($folder in (Get-ChildItem -LiteralPath $ServerAddonsDir -Directory -ErrorAction SilentlyContinue)) {
        $matched = $false
        foreach ($modId in $allowed.Keys) {
            if ($folder.Name -like "*_$modId") {
                $matched = $true
                break
            }
        }

        if ($matched) { continue }

        $dest = Join-Path $quarantineRoot $folder.Name
        if (Test-Path -LiteralPath $dest) {
            Remove-Item -LiteralPath $dest -Recurse -Force -ErrorAction SilentlyContinue
        }
        Move-Item -LiteralPath $folder.FullName -Destination $dest -Force
        Write-Host "  Quarantined extra addon: $($folder.Name)" -ForegroundColor Yellow
        $quarantined++
    }

    if ($quarantined -gt 0) {
        Write-Host "  Server addons trimmed to $($allowed.Count) mod IDs ($quarantined extra folder(s) moved off -addonsDir)" -ForegroundColor Green
    }
    else {
        Write-Host "  Server addons already match mod list ($($allowed.Count) IDs)" -ForegroundColor DarkGray
    }
}

function Ensure-HCIPlaytestLiteralHostJoinParity {
    param(
        [string[]]$ModIds,
        [string]$ServerAddonsDir = (Get-HCIServerAddonsDir)
    )

    Write-Host ''
    Write-Host 'Literal addon parity (prune server + robocopy mirror to client)...' -ForegroundColor Cyan
    Sync-HCIPlaytestServerAddonsToModList -ModIds $ModIds -ServerAddonsDir $ServerAddonsDir
    Mirror-HCIPlaytestServerAddonsToClient -SourceAddonsDir $ServerAddonsDir
}

function Get-HCIPlaytestVmErrorModeArgs {
    <#
    Suppress blocking VME/script assert modal dialogs; errors still land in script.log.
    Pair with Start-HCIReforgerScriptErrorWatcher for dialogs that still appear.
    #>
    return @('-VMErrorMode', 'log_only')
}

function Start-HCIReforgerScriptErrorWatcher {
    param(
        [int]$PollMs = 500,
        [int]$DurationMinutes = 0
    )

    $watcherScript = Join-Path $PSScriptRoot 'Start-ReforgerScriptErrorWatcher.ps1'
    if (-not (Test-Path -LiteralPath $watcherScript)) {
        Write-Host '  script-error watcher not found (skip)' -ForegroundColor DarkGray
        return $null
    }

    $args = @(
        '-NoProfile', '-ExecutionPolicy', 'Bypass',
        '-File', $watcherScript,
        '-PollMs', "$PollMs",
        '-Quiet'
    )
    if ($DurationMinutes -gt 0) {
        $args += @('-DurationMinutes', "$DurationMinutes")
    }

    $job = Start-Job -ScriptBlock {
        param($a)
        & powershell.exe @a
    } -ArgumentList (, $args)

    Write-Host '  script-error watcher started (auto Abort on VME dialogs)' -ForegroundColor DarkGray
    return $job
}

function Stop-HCIReforgerScriptErrorWatcher {
    param($Job)
    if (-not $Job) { return }
    Stop-Job -Job $Job -ErrorAction SilentlyContinue
    Remove-Job -Job $Job -Force -ErrorAction SilentlyContinue
}

function Format-ReforgerServerArgumentString {
    param([string[]]$Tokens)

    return (($Tokens | ForEach-Object {
        if ($_ -match '[\s"]') {
            '"{0}"' -f ($_ -replace '"', '\"')
        }
        else {
            $_
        }
    }) -join ' ')
}

function Assert-HCIPlaytestAppsClosed {
    $names = @('ArmaReforgerWorkbenchSteam', 'ArmaReforgerSteam')
    $running = @(
        Get-Process -ErrorAction SilentlyContinue |
            Where-Object { $names -contains $_.ProcessName }
    )

    if ($running.Count -gt 0) {
        Write-Host ''
        Write-Host 'Warning: close Arma Reforger / Workbench before syncing mods.' -ForegroundColor Yellow
        Write-Host "Running: $($running.ProcessName -join ', ')" -ForegroundColor Yellow
        Write-Host ''
    }
}

function Enable-HCIPlaytestIntegration {
    param(
        [string]$ScriptRoot = $PSScriptRoot,
        [ValidateSet('Worthy', 'Ballista')]
        [string]$Map = 'Worthy'
    )

    $integrationScript = Join-Path $ScriptRoot 'integration\Deploy-IntegrationMode.ps1'
    $fallbackScript = Join-Path $ScriptRoot 'integration\Set-IntegrationFallback.ps1'
    $layerScript = Join-Path $ScriptRoot 'Try-WorkbenchLayer.ps1'

    Write-Host ''
    Write-Host 'Playtest integration: interconnected mode + playable layer ...' -ForegroundColor Yellow
    & $integrationScript -Mode interconnected -Target server
    & $fallbackScript -Action disable -Target server
    & $layerScript playable -Map $Map -NoExtraLayers
}
