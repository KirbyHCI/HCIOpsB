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
            ForEach-Object {
                $line = ($_.Trim() -split '#', 2)[0].Trim().ToUpper()
                if ($line -match '^([0-9A-F]{16})') { $matches[1] }
            } |
            Where-Object { $_ }
    )
}

function Get-HCIOpsBPlaytestLaunchModIds {
    $blockedIds = [System.Collections.Generic.HashSet[string]]::new([System.StringComparer]::OrdinalIgnoreCase)
    [void]$blockedIds.Add('6953225C8BFB487C') # Ambient Renegades (freeze triage)
    [void]$blockedIds.Add('68D8F6DC0619FF94') # Ambient Civilians (F5 crash / PreloadWorld burst)
    [void]$blockedIds.Add('691950648C6A5F2A') # SEKA Player Persistence System (removed — crash triage)

    $ids = [ordered]@{}
    foreach ($path in @(
        (Get-HCIOpsBPlaytestModsListPath)
        (Join-Path $script:HCIOpsBPlaytestRoot 'presets\mods.factionsb-compile.txt')
    )) {
        foreach ($modId in (Read-HCIOpsBModIdList -Path $path)) {
            if ($blockedIds.Contains($modId)) { continue }
            $ids[$modId] = $true
        }
    }
    foreach ($modId in (Get-HCIPlaytestLocalModIds)) {
        if ($blockedIds.Contains($modId)) { continue }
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
    $workbenchRdb = Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\profile\resourceDatabase.rdb'

    if (-not (Test-Path -LiteralPath $sourceRdb) -and (Test-Path -LiteralPath $workbenchRdb)) {
        $wbSize = (Get-Item -LiteralPath $workbenchRdb).Length
        if ($wbSize -gt 10000) {
            Copy-Item -LiteralPath $workbenchRdb -Destination $sourceRdb -Force
            Write-Host "  resourceDatabase.rdb copied from Workbench profile -> repo ($wbSize bytes)" -ForegroundColor Green
        }
    }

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
  3. Re-run .\scripts\Start-HCIOpsBWorldSim.ps1
"@
}

function Ensure-HCIOpsBWorldSimLayer {
    param(
        [ValidateSet('VPS', 'STANDALONE', 'LOCAL')]
        [string]$IntegrationMode = 'VPS'
    )

    Ensure-HCIOpsBPlaytestLayer -IntegrationMode $IntegrationMode
}

function Test-HCIOpsBCustomPmcHqLayer {
    param([string]$LayerPath)

    if (-not (Test-Path -LiteralPath $LayerPath)) { return $false }
    $text = Get-Content -LiteralPath $LayerPath -Raw
    if ($text -match 'coords 1242 0\.875 3176') { return $false }
    if ($text -match 'HOB_Spawn_PMC' -and $text -match 'coords 18[0-9]{2}\.') { return $true }
    if ($text -match 'HOB_QuartermasterDesk' -and $text -match 'coords 18[0-9]{2}\.') { return $true }
    return $false
}

function Get-HCIOpsBDirectSpawnPreset {
    param(
        [ValidateSet('Civ', 'Cop', 'GRS', 'ION', 'PMC')]
        [string]$SpawnAs
    )

    switch ($SpawnAs) {
        'PMC' {
            return Get-HCIOpsBPmcDirectSpawnPreset
        }
        'Civ' {
            return @{
                Prefab = '{22E43956740A6794}Prefabs/Characters/Factions/CIV/GenericCivilians/Character_CIV_Randomized.et'
                Faction = 'CIV'
                Label = 'civilian'
            }
        }
        'Cop' {
            return @{
                Prefab = '{D3DBDAF6FCB17FAF}Prefabs/Characters/Factions/BLUFOR/Police/Character_Police_Armed.et'
                Faction = 'US'
                Label = 'police'
            }
        }
        'GRS' {
            return @{
                Prefab = '{4CA264E1159691CA}Prefabs/Characters/Factions/GRSPMC/Character_GRS_PMCRifleman_Variant_1.et'
                Faction = 'GRSPMC'
                Label = 'grs pmc'
            }
        }
        'ION' {
            return @{
                Prefab = '{CBE926A2584FB99D}Prefabs/Characters/Factions/INDFOR/RHS_ION/RandomSoldiers/Character_RHS_ION_Rifleman_Random.et'
                Faction = 'RHS_ION'
                Label = 'ion'
            }
        }
    }
}

function Write-HCIOpsBLayerFile {
    param(
        [string]$LayerPath,
        [string]$Text
    )

    $utf8NoBom = New-Object System.Text.UTF8Encoding $false
    [System.IO.File]::WriteAllText($LayerPath, $Text, $utf8NoBom)
}

function Remove-HCIOpsBLayerDuplicateFactionManager {
    param([string]$LayerPath)

    $text = Get-Content -LiteralPath $LayerPath -Raw
    $updated = [regex]::Replace(
        $text,
        '(?ms)^SCR_FactionManager\s+HOB_FactionManager1\s*:.*?^\}\r?\n',
        ''
    )
    if ($updated -ne $text) {
        Write-HCIOpsBLayerFile -LayerPath $LayerPath -Text $updated
    }
}

function Set-HCIOpsBDirectSpawnOnLayer {
    param(
        [string]$LayerPath,
        [ValidateSet('Civ', 'Cop', 'GRS', 'ION', 'PMC')]
        [string]$SpawnAs
    )

    $preset = Get-HCIOpsBDirectSpawnPreset -SpawnAs $SpawnAs
    if (-not $preset) {
        throw "Unknown SpawnAs preset: $SpawnAs"
    }

    $requireSelection = 1
    if ($preset.ContainsKey('RequireCharacterSelection') -and -not $preset.RequireCharacterSelection) {
        $requireSelection = 0
    }

    $text = Get-Content -LiteralPath $LayerPath -Raw
    $text = [regex]::Replace(
        $text,
        '(?ms)^\s*HOB_DirectSpawnBootstrapComponent\s+"\{8F3C91D400000154\}"\s*\{.*?^\s*\}\r?\n',
        ''
    )

    $directSpawnBlock = @"
  HOB_DirectSpawnBootstrapComponent "{8F3C91D400000154}" {
   m_sCharacterPrefab "$($preset.Prefab)"
   m_sSpawnFaction "$($preset.Faction)"
   m_sSpawnLabel "$($preset.Label)"
   m_bRequireCharacterSelection $requireSelection
  }
"@

    $text = [regex]::Replace(
        $text,
        '(?ms)(\s*HOB_PlaytestPlayerSpawnComponent\s+"\{8F3C91D400000140\}"\s*\{\s*.*?\s*\}\r?\n)',
        ('$1' + $directSpawnBlock + "`r`n"),
        1
    )

    # Spawn mode is a player-body flow, not GM deployment.
    $text = [regex]::Replace($text, '(m_bAutoGrantGameMaster\s+)\d+', '${1}0', 1)

    # GameMode_Editor_Full already owns a FactionManager — never add a second on the layer.
    Remove-HCIOpsBLayerDuplicateFactionManager -LayerPath $LayerPath

    Write-HCIOpsBLayerFile -LayerPath $LayerPath -Text $text
}

function Remove-HCIOpsBDirectSpawnFromLayer {
    param([string]$LayerPath)

    if (-not (Test-Path -LiteralPath $LayerPath)) {
        return
    }

    $text = Get-Content -LiteralPath $LayerPath -Raw
    $updated = [regex]::Replace(
        $text,
        '(?ms)^\s+HOB_DirectSpawnBootstrapComponent\s+.*?\r?\n\s+\}\r?\n',
        ''
    )
    if ($updated -eq $text) {
        return
    }

    $updated = [regex]::Replace($updated, '(m_bAutoGrantGameMaster\s+)0', '${1}1', 1)
    Write-HCIOpsBLayerFile -LayerPath $LayerPath -Text $updated
}

function Repair-HCIOpsBPlaytestLayerFile {
    param([string]$LayerPath)

    Remove-HCIOpsBLayerDuplicateFactionManager -LayerPath $LayerPath
    Remove-HCIOpsBDirectSpawnFromLayer -LayerPath $LayerPath
}

function Ensure-HCIOpsBStablePlaytestLayer {
    param(
        [ValidateSet('VPS', 'STANDALONE', 'LOCAL')]
        [string]$IntegrationMode = 'LOCAL'
    )

    Ensure-HCIOpsBPlaytestLayer -IntegrationMode $IntegrationMode -SpawnAs ''
    $target = Join-Path (Join-Path $script:HCIOpsBPlaytestRoot 'Worlds\MP\HOB_WorthyIslands_Layers') 'default.layer'
    Repair-HCIOpsBPlaytestLayerFile -LayerPath $target
    Write-Host '  default.layer: stable playtest (GM deploy, no DirectSpawn injection)' -ForegroundColor Green
}

function Ensure-HCIOpsBPlaytestLayer {
    param(
        [ValidateSet('VPS', 'STANDALONE', 'LOCAL')]
        [string]$IntegrationMode = 'STANDALONE',
        [ValidateSet('', 'Civ', 'Cop', 'GRS', 'ION', 'PMC')]
        [string]$SpawnAs = ''
    )

    $layerDir = Join-Path $script:HCIOpsBPlaytestRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
    $target = Join-Path $layerDir 'default.layer'

    if (Test-HCIOpsBCustomPmcHqLayer -LayerPath $target) {
        if ($SpawnAs) {
            Set-HCIOpsBDirectSpawnOnLayer -LayerPath $target -SpawnAs $SpawnAs
            Write-Host "  default.layer: kept custom HQ placements + injected direct spawn $SpawnAs" -ForegroundColor Yellow
            return
        }

        Repair-HCIOpsBPlaytestLayerFile -LayerPath $target
        Write-Host '  default.layer: keeping your PMC HQ placements (not overwriting with template)' -ForegroundColor Yellow
        return
    }

    $sourceName = switch ($IntegrationMode) {
        'STANDALONE' { 'default.layer.playtest-standalone' }
        'LOCAL'      { 'default.layer.playtest-local' }
        default      { 'default.layer.playtest-vps' }
    }
    $source = Join-Path $layerDir $sourceName
    $target = Join-Path $layerDir 'default.layer'

    if (-not (Test-Path -LiteralPath $source)) {
        throw "Missing playtest layer: $source"
    }

    Copy-Item -LiteralPath $source -Destination $target -Force
    if ($SpawnAs) {
        Set-HCIOpsBDirectSpawnOnLayer -LayerPath $target -SpawnAs $SpawnAs
    }
    else {
        Repair-HCIOpsBPlaytestLayerFile -LayerPath $target
    }
    if ($SpawnAs) {
        Write-Host "  default.layer <- $sourceName (WorldSim $IntegrationMode + injected direct spawn $SpawnAs)" -ForegroundColor Green
    }
    else {
        Write-Host "  default.layer <- $sourceName (WorldSim deferred $IntegrationMode)" -ForegroundColor Green
    }
}

function Ensure-HCIOpsBDedicatedPlaytestLayer {
    $layerDir = Join-Path $script:HCIOpsBPlaytestRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
    $playable = Join-Path $layerDir 'default.layer.playable'
    $target = Join-Path $layerDir 'default.layer'

    if (-not (Test-Path -LiteralPath $playable)) {
        throw "Missing dedicated playtest layer: $playable"
    }

    Copy-Item -LiteralPath $playable -Destination $target -Force
    Write-Host '  default.layer <- default.layer.playable (join-debug, no WorldSim)' -ForegroundColor Green
}

function Test-LocalWorldSimHealth {
    param(
        [int]$Port = 8795,
        [int]$TimeoutSec = 2
    )

    $url = "http://127.0.0.1:$Port/health"
    try {
        $response = Invoke-WebRequest -Uri $url -UseBasicParsing -TimeoutSec $TimeoutSec
        return ($response.StatusCode -eq 200)
    }
    catch {
        return $false
    }
}

function Ensure-LocalWorldSimApi {
    param(
        [int]$Port = 8795,
        [int]$StartupWaitSec = 30,
        [switch]$InstallDeps
    )

    if (Test-LocalWorldSimHealth -Port $Port) {
        Write-Host "  Local WorldSim API already up (http://127.0.0.1:$Port/health)" -ForegroundColor Green
        return
    }

    $serviceRoot = Join-Path $script:HCIOpsBPlaytestRoot 'services\worldsim'
    if (-not (Test-Path -LiteralPath $serviceRoot)) {
        throw "Missing worldsim service: $serviceRoot"
    }

    $venvPython = Join-Path $serviceRoot '.venv\Scripts\python.exe'
    if (-not (Test-Path -LiteralPath $venvPython) -or $InstallDeps) {
        Write-Host '  Creating local WorldSim venv + installing requirements...' -ForegroundColor DarkGray
        $py = Get-Command python -ErrorAction SilentlyContinue
        if (-not $py) {
            throw 'python not found on PATH — install Python 3.11+ for local WorldSim'
        }
        & $py.Source -m venv (Join-Path $serviceRoot '.venv')
        & $venvPython -m pip install --upgrade pip | Out-Null
        & $venvPython -m pip install -r (Join-Path $serviceRoot 'requirements.txt')
    }

    if (-not (Test-Path -LiteralPath $venvPython)) {
        throw "Failed to create venv python at $venvPython"
    }

    Write-Host "  Starting local WorldSim API on 127.0.0.1:$Port ..." -ForegroundColor DarkGray
    $env:HOB_WORLDSIM_TOKEN = ''
    Start-Process -FilePath $venvPython `
        -ArgumentList @('-m', 'uvicorn', 'app.main:app', '--host', '127.0.0.1', '--port', "$Port") `
        -WorkingDirectory $serviceRoot `
        -WindowStyle Hidden | Out-Null

    $deadline = (Get-Date).AddSeconds($StartupWaitSec)
    while ((Get-Date) -lt $deadline) {
        if (Test-LocalWorldSimHealth -Port $Port) {
            Write-Host "  Local WorldSim API ready (http://127.0.0.1:$Port/health)" -ForegroundColor Green
            return
        }
        Start-Sleep -Milliseconds 500
    }

    throw "Local WorldSim API did not respond on http://127.0.0.1:$Port/health within ${StartupWaitSec}s"
}

function Ensure-HCIOpsBSpawnTestLayer {
    $layerDir = Join-Path $script:HCIOpsBPlaytestRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
    $source = Join-Path $layerDir 'default.layer.spawntest'
    if (-not (Test-Path -LiteralPath $source)) {
        $source = Join-Path $layerDir '_archived\default.layer.spawntest'
    }
    $target = Join-Path $layerDir 'default.layer'

    if (-not (Test-Path -LiteralPath $source)) {
        throw "Missing spawn-test layer: default.layer.spawntest"
    }

    Copy-Item -LiteralPath $source -Destination $target -Force
    Write-Host '  default.layer <- default.layer.spawntest (vanilla CIV auto-spawn)' -ForegroundColor Green
}

function Get-HCIOpsBPlaytestMatchedModIds {
    <#
    Single mod list for dedicated server AND client join. No exclusions.
    ACE Captives + Ambient Civilians/Renegades stay loaded; AC startup is deferred in-game.
    #>
    return @(Get-HCIOpsBPlaytestLaunchModIds)
}

function Get-HCIOpsBPlaytestRuntimeLaunchModIds {
    return @(Get-HCIOpsBPlaytestMatchedModIds)
}

function Prepare-HCIOpsBPlaytestClientJoin {
    <#
    Return the exact -addons list the server uses.
    Prune + mirror addons so client search paths are byte-identical to server -addonsDir.
    #>
    $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBPlaytestModsListPath
    Restore-HCIPlaytestAmbientModsFromQuarantine

    $serverRunning = Get-Process -Name ArmaReforgerServer -ErrorAction SilentlyContinue
    if ($serverRunning) {
        Write-Host '  Server running — skipping HCIOpsB redeploy (restart server after script edits)' -ForegroundColor Yellow
    }
    else {
        Install-HCIOpsBServerProjects
    }

    $modIds = @(Get-HCIOpsBPlaytestMatchedModIds)
    if (-not $serverRunning) {
        Ensure-HCIPlaytestLiteralHostJoinParity -ModIds $modIds
    }
    else {
        Write-Host '  Server running — robocopy mirror only (no prune/redeploy)' -ForegroundColor Yellow
        Mirror-HCIPlaytestServerAddonsToClient
    }
    return $modIds
}

function Get-HCIOpsBServerSessionFromLog {
    param(
        [string]$ServerLogRoot = (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer-HCIOpsB\logs'),
        [string]$ScenarioHint = ''
    )

    $sessions = @(Get-ChildItem -LiteralPath $ServerLogRoot -Directory -Filter 'logs_*' -ErrorAction SilentlyContinue |
        Sort-Object LastWriteTime -Descending)

    foreach ($session in $sessions) {
        $console = Join-Path $session.FullName 'console.log'
        if (-not (Test-Path -LiteralPath $console)) { continue }
        $head = Get-Content -LiteralPath $console -TotalCount 20 -ErrorAction SilentlyContinue
        $headText = ($head -join ' ')
        if ($headText -notmatch '-server ') { continue }
        if ($ScenarioHint -and $headText -notmatch [regex]::Escape($ScenarioHint)) { continue }
        return $session
    }

    return $null
}

function Get-HCIOpsBServerModIdsFromLog {
    param(
        [string]$ServerLogRoot = (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer-HCIOpsB\logs'),
        [string]$ScenarioHint = ''
    )

    $session = Get-HCIOpsBServerSessionFromLog -ServerLogRoot $ServerLogRoot -ScenarioHint $ScenarioHint
    if (-not $session) { return @() }

    $console = Join-Path $session.FullName 'console.log'
    $line = Select-String -LiteralPath $console -Pattern '^.*CLI Params:.*-addons ' | Select-Object -First 1
    if (-not $line) { return @() }

    $m = [regex]::Match($line.Line, '-addons ([0-9A-F,]+)')
    if (-not $m.Success) { return @() }

    return @(
        ($m.Groups[1].Value -split ',') |
            ForEach-Object { $_.Trim().ToUpper() } |
            Where-Object { $_ }
    )
}

function Get-HCIOpsBVanillaBastardMatchedModIds {
    $fromLog = @(Get-HCIOpsBServerModIdsFromLog -ScenarioHint '28_VanillaBastard')
    if ($fromLog.Count -gt 0) {
        return $fromLog
    }
    return @(Get-HCIOpsBPlaytestLaunchModIds)
}

function Assert-HCIOpsBPlaytestModsMatchServerLog {
    param(
        [string[]]$ClientModIds,
        [string]$ServerLogRoot = (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerServer-HCIOpsB\logs'),
        [string]$ScenarioHint = ''
    )

    $serverIds = @(Get-HCIOpsBServerModIdsFromLog -ServerLogRoot $ServerLogRoot -ScenarioHint $ScenarioHint)
    if ($serverIds.Count -eq 0) {
        Write-Host '  Server log mod list not found (server may still be booting)' -ForegroundColor Yellow
        return
    }

    $clientIds = @($ClientModIds | ForEach-Object { $_.ToUpper() })
    $serverSorted = @($serverIds | Sort-Object)
    $clientSorted = @($clientIds | Sort-Object)
    $diff = @(Compare-Object $serverSorted $clientSorted)
    $onlyServer = @($diff | Where-Object SideIndicator -eq '<=')
    $onlyClient = @($diff | Where-Object SideIndicator -eq '=>')

    if ($onlyServer.Count -eq 0 -and $onlyClient.Count -eq 0 -and $serverIds.Count -eq $clientIds.Count) {
        $orderMatch = ($serverIds -join ',') -eq ($clientIds -join ',')
        if ($orderMatch) {
            Write-Host "  Mod list verified: $($clientIds.Count) IDs, order matches server" -ForegroundColor Green
        }
        else {
            Write-Host "  Mod IDs match ($($clientIds.Count)) but ORDER differs - using server log order for join" -ForegroundColor Yellow
        }
        return
    }

    throw @"
Server/client -addons mismatch (server $($serverIds.Count) vs client $($clientIds.Count)).

Only on server: $($onlyServer.InputObject -join ', ')
Only on client: $($onlyClient.InputObject -join ', ')

Restart server, then join again without redeploying local projects while server is up.
"@
}

function Get-HCIOpsBSpawnTestScenarioId {
    return '{8F3C91D400000003}Missions/25_HOB_WorthyIslands.conf'
}

function Get-HCIOpsBSpawnTestLaunchModIds {
    return @(Get-HCIOpsBPlaytestMatchedModIds)
}

function Start-HCIOpsBSpawnTestServer {
    param(
        [int]$BindPort = 2001,
        [string]$ServerProfileName = 'ArmaReforgerServer-HCIOpsB'
    )

    Start-HCIOpsBDedicatedServer `
        -ScenarioId (Get-HCIOpsBSpawnTestScenarioId) `
        -ServerProfileName $ServerProfileName `
        -BindPort $BindPort `
        -LayerSetup { Ensure-HCIOpsBSpawnTestLayer } `
        -RuntimeModIds (Get-HCIOpsBPlaytestMatchedModIds)
}

function Ensure-HCIOpsBLocalNoSimLayer {
    Ensure-HCIOpsBStablePlaytestLayer -IntegrationMode STANDALONE
}

function Set-HCIOpsBPmcDirectSpawnOnLayer {
    param([string]$LayerPath)

    Set-HCIOpsBDirectSpawnOnLayer -LayerPath $LayerPath -SpawnAs PMC
}

function Get-HCIOpsBPmcDirectSpawnPreset {
    return @{
        Prefab = '{9A7C4D1F00000181}Prefabs/Characters/PMC/HFB_PMC_Rifleman_M4.et'
        Faction = 'HFB_PMC'
        Label = 'hfb pmc rifleman'
        RequireCharacterSelection = $false
    }
}

function Ensure-HCIOpsBPmcSpawnLayer {
    Ensure-HCIOpsBStablePlaytestLayer -IntegrationMode LOCAL
}

function Get-HCIOpsBPmcSpawnScenarioId {
    return '{8F3C91D400000003}Missions/25_HOB_WorthyIslands.conf'
}

function Start-HCIOpsBPmcSpawnServer {
    param(
        [int]$BindPort = 2001,
        [string]$ServerProfileName = 'ArmaReforgerServer-HCIOpsB'
    )

    Start-HCIOpsBDedicatedServer `
        -ScenarioId (Get-HCIOpsBPmcSpawnScenarioId) `
        -ServerProfileName $ServerProfileName `
        -BindPort $BindPort `
        -LayerSetup { Ensure-HCIOpsBPmcSpawnLayer } `
        -RuntimeModIds (Get-HCIOpsBPlaytestMatchedModIds)
}

function Install-HCIOpsBVanillaBastardProjects {
    $serverAddonsDir = Get-HCIServerAddonsDir
    if (-not (Test-Path -LiteralPath $serverAddonsDir)) {
        New-Item -ItemType Directory -Path $serverAddonsDir -Force | Out-Null
    }

    $factionsRoot = Get-HCIFactionsBRoot -ProjectRoot $script:HCIOpsBPlaytestRoot
    $patchesRoot = Join-Path (Split-Path -Parent $script:HCIOpsBPlaytestRoot) 'HCIMission\hci-patches'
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
        },
        @{
            Folder = 'HCIPatches_C8F5A3E2B6D47910'
            Title  = 'HCI Patches'
            Path   = $patchesRoot
        }
    )

    Write-Host ''
    Write-Host 'Deploying vanilla bastard local projects ...' -ForegroundColor Cyan
    foreach ($project in $projects) {
        if (-not (Test-Path -LiteralPath $project.Path)) {
            throw "Project folder not found for $($project.Title): $($project.Path)"
        }
        $destPath = Join-Path $serverAddonsDir $project.Folder
        Copy-HCIPlaytestProjectSnapshot -SourcePath $project.Path -DestPath $destPath -Title $project.Title
    }

    Ensure-HCIOpsBServerResourceDatabase -SourceRoot $script:HCIOpsBPlaytestRoot -ServerAddonsDir $serverAddonsDir

    $versions = Get-HCILocalPlaytestModVersions
    foreach ($entry in @(
        @{ Id = '8F3C91D4A6B27E50'; Folder = 'HCIOpsB_8F3C91D4A6B27E50'; Name = 'HCI Ops B' }
        @{ Id = '9A7C4D1F3B5F6208'; Folder = 'HCIFactionsB_9A7C4D1F3B5F6208'; Name = 'HCI FactionsB' }
        @{ Id = 'C8F5A3E2B6D47910'; Folder = 'HCIPatches_C8F5A3E2B6D47910'; Name = 'HCI Patches' }
    )) {
        if ($versions.ContainsKey($entry.Id)) {
            Write-HCILocalModServerData -FolderPath (Join-Path $serverAddonsDir $entry.Folder) `
                -ModId $entry.Id -Name $entry.Name -Version $versions[$entry.Id]
        }
    }

    Write-Host "  Server addons: $serverAddonsDir" -ForegroundColor DarkGray
}

function Install-HCIOpsBServerProjects {
    if ($env:HCI_PLAYTEST_MODS_LIST -and (Test-Path -LiteralPath $env:HCI_PLAYTEST_MODS_LIST)) {
        $coreList = (Resolve-Path -LiteralPath (Get-HCIOpsBVanillaCoreModsListPath)).Path
        $bastardList = (Resolve-Path -LiteralPath (Get-HCIOpsBVanillaBastardModsListPath)).Path
        $activeList = (Resolve-Path -LiteralPath $env:HCI_PLAYTEST_MODS_LIST).Path
        if ($activeList -eq $coreList) {
            Install-HCIOpsBVanillaCoreProjects
            return
        }
        if ($activeList -eq $bastardList) {
            Install-HCIOpsBVanillaBastardProjects
            return
        }
    }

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
        [string]$ServerPath = '',
        [scriptblock]$LayerSetup = { Ensure-HCIOpsBPlaytestLayer -IntegrationMode STANDALONE },
        [string[]]$RuntimeModIds = $null,
        [switch]$VanillaBastard,
        [switch]$VanillaCore
    )

    if ($VanillaCore) {
        $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBVanillaCoreModsListPath
    }
    elseif ($VanillaBastard) {
        $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBVanillaBastardModsListPath
    }
    elseif ($env:HCI_PLAYTEST_MODS_LIST -and (Test-Path -LiteralPath $env:HCI_PLAYTEST_MODS_LIST)) {
        $coreList = (Resolve-Path -LiteralPath (Get-HCIOpsBVanillaCoreModsListPath)).Path
        $bastardList = (Resolve-Path -LiteralPath (Get-HCIOpsBVanillaBastardModsListPath)).Path
        $activeList = (Resolve-Path -LiteralPath $env:HCI_PLAYTEST_MODS_LIST).Path
        if ($activeList -eq $coreList -or $activeList -eq $bastardList) {
            Remove-Item Env:HCI_PLAYTEST_MODS_LIST -ErrorAction SilentlyContinue
        }
    }
    if (-not $env:HCI_PLAYTEST_MODS_LIST) {
        $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBPlaytestModsListPath
    }
    Set-HCIPlaytestRelaxedModValidation -Enabled $true

    & $LayerSetup
    Install-HCIOpsBServerProjects
    Restore-HCIPlaytestAmbientModsFromQuarantine

    if ($RuntimeModIds) {
        $allModIds = @($RuntimeModIds)
    }
    else {
        $allModIds = Get-HCIOpsBPlaytestLaunchModIds
    }
    $missing = Sync-HCIPlaytestServerModFolders -ModIds $allModIds
    if ($missing.Count -gt 0) {
        throw @"
Server is missing $($missing.Count) required mod folder(s):
  $($missing -join ', ')

Subscribe/download them in Workbench (or Steam), then re-run Start-HCIOpsBPlaytest.
Known blocker from last crash: 65EF16962A8D9840 (Press Gear - Expanded).
"@
    }

    if (-not $RuntimeModIds) {
        $modIds = Get-HCIOpsBPlaytestMatchedModIds
    }
    else {
        $modIds = @($RuntimeModIds)
    }

    Ensure-HCIPlaytestLiteralHostJoinParity -ModIds $modIds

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

function Read-GprojDependencyModIds {
    param([string]$GprojPath)

    if (-not (Test-Path -LiteralPath $GprojPath)) {
        return @()
    }

    $ids = [ordered]@{}
    foreach ($match in [regex]::Matches((Get-Content -LiteralPath $GprojPath -Raw), '"([0-9A-F]{16})"')) {
        $ids[$match.Groups[1].Value] = $true
    }
    return @($ids.Keys)
}

function Get-HCIOpsBVanillaBastardBlockedModIds {
    return @(
        '6953225C8BFB487C' # Ambient Renegades
        '68D8F6DC0619FF94' # Ambient Civilians
        '691950648C6A5F2A' # SEKA persistence
    )
}

function Get-HCIOpsBVanillaBastardModsListPath {
    return Join-Path $script:HCIOpsBPlaytestRoot 'presets\mods.vanilla-bastard.txt'
}

function Get-HCIOpsBVanillaBastardModIds {
    $blockedIds = [System.Collections.Generic.HashSet[string]]::new(
        [System.StringComparer]::OrdinalIgnoreCase)
    foreach ($modId in (Get-HCIOpsBVanillaBastardBlockedModIds)) {
        [void]$blockedIds.Add($modId)
    }

    $factionsRoot = Get-HCIFactionsBRoot -ProjectRoot $script:HCIOpsBPlaytestRoot
    $hciMissionRoot = Join-Path (Split-Path -Parent $script:HCIOpsBPlaytestRoot) 'HCIMission'
    $ids = [ordered]@{}

    foreach ($path in @(
        (Get-HCIOpsBVanillaBastardModsListPath)
        (Join-Path $script:HCIOpsBPlaytestRoot 'presets\mods.factionsb-compile.txt')
    )) {
        foreach ($modId in (Read-HCIOpsBModIdList -Path $path)) {
            if (-not $blockedIds.Contains($modId)) { $ids[$modId] = $true }
        }
    }

    foreach ($gproj in @(
        (Join-Path $script:HCIOpsBPlaytestRoot 'addon.gproj')
        (Join-Path $factionsRoot 'addon.gproj')
        (Join-Path $hciMissionRoot 'hci-patches\addon.gproj')
    )) {
        foreach ($modId in (Read-GprojDependencyModIds -GprojPath $gproj)) {
            if (-not $blockedIds.Contains($modId)) { $ids[$modId] = $true }
        }
    }

    foreach ($modId in (Get-HCIPlaytestLocalModIds)) {
        if (-not $blockedIds.Contains($modId)) { $ids[$modId.ToUpperInvariant()] = $true }
    }

    # HCIPatches is a local sibling project, not in HCIOpsB Get-HCIPlaytestLocalModIds.
    $ids['C8F5A3E2B6D47910'] = $true

    return @($ids.Keys)
}

function Get-HCIOpsBVanillaBastardScenarioId {
    return '{8F3C91D400000007}Missions/28_VanillaBastard.conf'
}

function Backup-HCIOpsBPmcLayerIfNeeded {
    $layerDir = Join-Path $script:HCIOpsBPlaytestRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
    $current = Join-Path $layerDir 'default.layer'
    $backup = Join-Path $layerDir 'default.layer.pmc-hq'
    if (-not (Test-Path -LiteralPath $current)) { return }
    $text = Get-Content -LiteralPath $current -Raw
    if ($text -match 'coords 18[0-9]{2}\.' -and $text -match 'HOB_Spawn_PMC|HOB_QuartermasterDesk') {
        if (-not (Test-Path -LiteralPath $backup)) {
            Copy-Item -LiteralPath $current -Destination $backup -Force
            Write-Host '  Backed up PMC HQ default.layer -> default.layer.pmc-hq' -ForegroundColor DarkGray
        }
    }
}

function Use-HCIOpsBVanillaBastardLayer {
    Backup-HCIOpsBPmcLayerIfNeeded
    & (Join-Path $PSScriptRoot 'Try-WorkbenchLayer.ps1') vanilla-bastard
}

function Sync-HCIOpsBVanillaBastardAddons {
    if (Get-Process -Name ArmaReforgerServer, ArmaReforger, ArmaReforgerWorkbench, ArmaReforgerSteam -ErrorAction SilentlyContinue) {
        throw 'Close Reforger / Workbench / Server before syncing addons.'
    }

    $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBVanillaBastardModsListPath
    Install-HCIOpsBVanillaBastardProjects
    $modIds = @(Get-HCIOpsBVanillaBastardModIds)
    Ensure-HCIPlaytestLiteralHostJoinParity -ModIds $modIds -RepoRoot $script:HCIOpsBPlaytestRoot
    return $modIds
}

function Start-HCIOpsBVanillaBastardServer {
    param([int]$BindPort = 2001)

    $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBVanillaBastardModsListPath
    Set-HCIPlaytestRelaxedModValidation -Enabled $true
    Ensure-LocalWorldSimApi | Out-Null
    Use-HCIOpsBVanillaBastardLayer
    Install-HCIOpsBVanillaBastardProjects

    $modIds = @(Get-HCIOpsBPlaytestLaunchModIds)
    $missing = Sync-HCIPlaytestServerModFolders -ModIds $modIds
    if ($missing.Count -gt 0) {
        throw @"
Missing $($missing.Count) workshop mod folder(s) for vanilla bastard.
Restore full addon store: .\scripts\Setup-Workbench.ps1 -SkipPurge
Or download: .\scripts\Sync-MissingHCIOpsBMods.ps1

First missing: $($missing[0..4] -join ', ')
"@
    }

    Ensure-HCIPlaytestLiteralHostJoinParity -ModIds $modIds -RepoRoot $script:HCIOpsBPlaytestRoot

    Start-HCIOpsBDedicatedServer `
        -ScenarioId (Get-HCIOpsBVanillaBastardScenarioId) `
        -BindPort $BindPort `
        -LayerSetup { } `
        -RuntimeModIds $modIds `
        -VanillaBastard
}

function Prepare-HCIOpsBVanillaBastardClientJoin {
    $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBVanillaBastardModsListPath
    $serverRunning = Get-Process -Name ArmaReforgerServer -ErrorAction SilentlyContinue
    $modIds = @()
    if ($serverRunning) {
        Write-Host '  Server running — exact -addons from log + robocopy mirror' -ForegroundColor Yellow
        $fromLog = @(Get-HCIOpsBVanillaBastardMatchedModIds)
        $modIds = if ($fromLog.Count -gt 0) { $fromLog } else { @(Get-HCIOpsBVanillaBastardModIds) }
        Mirror-HCIPlaytestServerAddonsToClient
    }
    else {
        Install-HCIOpsBVanillaBastardProjects
        $modIds = @(Get-HCIOpsBVanillaBastardModIds)
        Ensure-HCIPlaytestLiteralHostJoinParity -ModIds $modIds -RepoRoot $script:HCIOpsBPlaytestRoot
    }
    return $modIds
}

function Get-HCIOpsBVanillaCoreModsListPath {
    return Join-Path $script:HCIOpsBPlaytestRoot 'presets\mods.hci-opsb-vanilla-core.txt'
}

function Get-HCIOpsBVanillaCoreGprojPath {
    return Join-Path $script:HCIOpsBPlaytestRoot 'config\addon.gproj.vanilla-core'
}

function Get-HCIOpsBVanillaCoreModIds {
    $blockedIds = [System.Collections.Generic.HashSet[string]]::new(
        [System.StringComparer]::OrdinalIgnoreCase)
    foreach ($modId in (Get-HCIOpsBVanillaBastardBlockedModIds)) {
        [void]$blockedIds.Add($modId)
    }

    $ids = [ordered]@{}
    foreach ($modId in (Read-HCIOpsBModIdList -Path (Get-HCIOpsBVanillaCoreModsListPath))) {
        if (-not $blockedIds.Contains($modId)) { $ids[$modId] = $true }
    }

    foreach ($modId in (Read-GprojDependencyModIds -GprojPath (Get-HCIOpsBVanillaCoreGprojPath))) {
        if (-not $blockedIds.Contains($modId)) { $ids[$modId] = $true }
    }

    foreach ($modId in (Get-HCIPlaytestLocalModIds)) {
        if ($modId -eq '9A7C4D1F3B5F6208' -or $modId -eq 'C8F5A3E2B6D47910') { continue }
        if (-not $blockedIds.Contains($modId)) { $ids[$modId.ToUpperInvariant()] = $true }
    }

    $ids['8F3C91D4A6B27E50'] = $true
    return @($ids.Keys)
}

function Get-HCIOpsBVanillaCoreScenarioId {
    return '{8F3C91D400000008}Missions/29_VanillaCore.conf'
}

function Get-HCIOpsBVanillaCoreMatchedModIds {
    $fromLog = @(Get-HCIOpsBServerModIdsFromLog -ScenarioHint '29_VanillaCore')
    if ($fromLog.Count -gt 0) {
        return $fromLog
    }
    return @(Get-HCIOpsBVanillaCoreModIds)
}

function Install-HCIOpsBVanillaCoreProjects {
    $serverAddonsDir = Get-HCIServerAddonsDir
    if (-not (Test-Path -LiteralPath $serverAddonsDir)) {
        New-Item -ItemType Directory -Path $serverAddonsDir -Force | Out-Null
    }

    & (Join-Path $PSScriptRoot 'Use-HCIOpsBAddonGproj.ps1') -Variant VanillaCore | Out-Null

    $projects = @(
        @{
            Folder = 'HCIOpsB_8F3C91D4A6B27E50'
            Title  = 'HCI Ops B'
            Path   = $script:HCIOpsBPlaytestRoot
        }
    )

    Write-Host ''
    Write-Host 'Deploying vanilla core local project (HCIOpsB only) ...' -ForegroundColor Cyan
    foreach ($project in $projects) {
        if (-not (Test-Path -LiteralPath $project.Path)) {
            throw "Project folder not found for $($project.Title): $($project.Path)"
        }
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

function Use-HCIOpsBVanillaCoreLayer {
    Backup-HCIOpsBPmcLayerIfNeeded
    & (Join-Path $PSScriptRoot 'Try-WorkbenchLayer.ps1') vanilla-core
}

function Start-HCIOpsBVanillaCoreServer {
    param([int]$BindPort = 2001)

    $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBVanillaCoreModsListPath
    Set-HCIPlaytestRelaxedModValidation -Enabled $true
    Use-HCIOpsBVanillaCoreLayer
    Install-HCIOpsBVanillaCoreProjects

    $modIds = @(Get-HCIOpsBVanillaCoreModIds)
    $missing = Sync-HCIPlaytestServerModFolders -ModIds $modIds
    if ($missing.Count -gt 0) {
        throw @"
Missing $($missing.Count) workshop mod folder(s) for vanilla core.
Restore full addon store: .\scripts\Setup-Workbench.ps1 -SkipPurge

First missing: $($missing[0..4] -join ', ')
"@
    }

    Ensure-HCIPlaytestLiteralHostJoinParity -ModIds $modIds -RepoRoot $script:HCIOpsBPlaytestRoot

    Start-HCIOpsBDedicatedServer `
        -ScenarioId (Get-HCIOpsBVanillaCoreScenarioId) `
        -BindPort $BindPort `
        -LayerSetup { } `
        -RuntimeModIds $modIds `
        -VanillaCore
}

function Prepare-HCIOpsBVanillaCoreClientJoin {
    $env:HCI_PLAYTEST_MODS_LIST = Get-HCIOpsBVanillaCoreModsListPath
    $serverRunning = Get-Process -Name ArmaReforgerServer -ErrorAction SilentlyContinue
    $modIds = @()
    if ($serverRunning) {
        Write-Host '  Server running — exact -addons from log + robocopy mirror' -ForegroundColor Yellow
        $fromLog = @(Get-HCIOpsBVanillaCoreMatchedModIds)
        $modIds = if ($fromLog.Count -gt 0) { $fromLog } else { @(Get-HCIOpsBVanillaCoreModIds) }
        Mirror-HCIPlaytestServerAddonsToClient
    }
    else {
        Install-HCIOpsBVanillaCoreProjects
        $modIds = @(Get-HCIOpsBVanillaCoreModIds)
        Ensure-HCIPlaytestLiteralHostJoinParity -ModIds $modIds -RepoRoot $script:HCIOpsBPlaytestRoot
    }
    return $modIds
}
