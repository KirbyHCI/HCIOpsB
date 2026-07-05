#Requires -Version 5.1
<#
.SYNOPSIS
    Apply a feature profile (F00-F09) to default.layer and optional local WorldSim.

.EXAMPLE
    .\scripts\Set-HCIOpsBFeatureProfile.ps1 -Profile F00
    .\scripts\Set-HCIOpsBFeatureProfile.ps1 -Profile F03
    .\scripts\Set-HCIOpsBFeatureProfile.ps1 -List
    .\scripts\Set-HCIOpsBFeatureProfile.ps1 -Show
#>
[CmdletBinding()]
param(
    [ValidateSet('F00', 'F01', 'F02', 'F03', 'F04', 'F05', 'F06', 'F07', 'F08', 'F09', '')]
    [string]$Profile = '',

    [switch]$List,
    [switch]$Show,
    [switch]$Next,
    [switch]$NoLayerCopy
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$repoRoot = Split-Path -Parent $PSScriptRoot
$configPath = Join-Path $repoRoot 'config\feature-profiles.json'
$activePath = Join-Path $repoRoot 'config\active-feature-profile.txt'
$layerDir = Join-Path $repoRoot 'Worlds\MP\HOB_WorthyIslands_Layers'
$commonPath = Join-Path $PSScriptRoot 'HCIOpsBPlaytestCommon.ps1'

function Get-FeatureProfileConfig {
    if (-not (Test-Path -LiteralPath $configPath)) {
        throw "Missing $configPath"
    }
    return (Get-Content -LiteralPath $configPath -Raw | ConvertFrom-Json)
}

function Get-ActiveFeatureProfileId {
    if (-not (Test-Path -LiteralPath $activePath)) {
        return 'F00'
    }
    return (Get-Content -LiteralPath $activePath -Raw).Trim()
}

function Set-LayerLineValue {
    param(
        [string[]]$Lines,
        [string]$Key,
        [string]$Value
    )

    $pattern = "^\s+$Key\s+"
    for ($i = 0; $i -lt $Lines.Count; $i++) {
        if ($Lines[$i] -match $pattern) {
            $indent = ($Lines[$i] -replace "^(\s+).*$", '$1')
            $Lines[$i] = "$indent$Key $Value"
            return $Lines
        }
    }
    throw "Layer patch failed - key not found: $Key"
}

function Update-WorldSimGameModeBlock {
    param(
        [string]$LayerPath,
        [object]$ProfileDef
    )

    $lines = @(Get-Content -LiteralPath $LayerPath)
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_eIntegrationMode' -Value $ProfileDef.integrationMode
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_ePlaytestProfile' -Value $ProfileDef.playtestProfile

    $urlValue = if ($ProfileDef.worldSimUrl) { $ProfileDef.worldSimUrl } else { '""' }
    if ($urlValue -ne '""' -and -not $urlValue.StartsWith('"')) {
        $urlValue = "`"$urlValue`""
    }
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_sWorldSimBaseUrlOverride' -Value $urlValue

    $amenities = if ($ProfileDef.enableAmenities) { 1 } else { 0 }
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_bFeatureEnableAmenities' -Value $amenities

    $statePoll = if ($ProfileDef.enableStatePoll) { 1 } else { 0 }
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_bFeatureEnableStatePoll' -Value $statePoll

    $lines = Set-LayerLineValue -Lines $lines -Key 'm_eFeaturePresenceMode' -Value $ProfileDef.presenceMode

    $presenceApply = if ($ProfileDef.enablePresenceApply) { 1 } else { 0 }
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_bFeatureEnablePresenceApply' -Value $presenceApply

    $doors = if ($ProfileDef.enableDoors) { 1 } else { 0 }
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_bFeatureEnableDoors' -Value $doors

    $ambient = if ($ProfileDef.enableAmbientCivilians) { 1 } else { 0 }
    $lines = Set-LayerLineValue -Lines $lines -Key 'm_bEnableAmbientCivilians' -Value $ambient

    Set-Content -LiteralPath $LayerPath -Value ($lines -join "`n") -Encoding utf8
}

$config = Get-FeatureProfileConfig

if ($List) {
    Write-Host ''
    Write-Host 'Feature profiles (enable in order):' -ForegroundColor Cyan
    foreach ($id in @($config.order)) {
        $def = $config.profiles.$id
        Write-Host ('  {0} - {1}' -f $id, $def.title) -ForegroundColor DarkGray
    }
    Write-Host ''
    Write-Host "Active: $(Get-ActiveFeatureProfileId)" -ForegroundColor Green
    return
}

if ($Show) {
    $active = Get-ActiveFeatureProfileId
    $def = $config.profiles.$active
    Write-Host ''
    Write-Host "Active profile: $active" -ForegroundColor Cyan
    Write-Host "  $($def.title)" -ForegroundColor DarkGray
    Write-Host "  $($def.notes)" -ForegroundColor DarkGray
    return
}

if ($Next) {
    $active = Get-ActiveFeatureProfileId
    $order = @($config.order)
    $idx = [array]::IndexOf($order, $active)
    if ($idx -lt 0 -or $idx -ge ($order.Count - 1)) {
        throw "No next profile after $active"
    }
    $Profile = $order[$idx + 1]
    Write-Host "Advancing $active -> $Profile" -ForegroundColor Yellow
}

if (-not $Profile) {
    $Profile = Get-ActiveFeatureProfileId
}

if (-not $config.profiles.$Profile) {
    throw "Unknown profile: $Profile"
}

$def = $config.profiles.$Profile
$templateName = if ($def.layerTemplate) { $def.layerTemplate } else { 'feature-baseline' }
$templatePath = Join-Path $layerDir "default.layer.$templateName"
$targetPath = Join-Path $layerDir 'default.layer'

if (-not (Test-Path -LiteralPath $templatePath)) {
    throw "Missing layer template: $templatePath"
}

if (-not $NoLayerCopy) {
    Copy-Item -LiteralPath $templatePath -Destination $targetPath -Force
    Update-WorldSimGameModeBlock -LayerPath $targetPath -ProfileDef $def
    Write-Host ('  default.layer from {0} (profile {1})' -f $templateName, $Profile) -ForegroundColor Green
}

Set-Content -LiteralPath $activePath -Value $Profile -Encoding utf8 -NoNewline

if ($def.startLocalWorldSim) {
    . $commonPath
    Ensure-LocalWorldSimApi | Out-Null
}
else {
    Write-Host '  Local WorldSim API not started (profile has startLocalWorldSim=false)' -ForegroundColor DarkGray
}

Write-Host ''
Write-Host "Feature profile $Profile applied." -ForegroundColor Cyan
Write-Host "  $($def.title)" -ForegroundColor DarkGray
Write-Host "  $($def.notes)" -ForegroundColor DarkGray
Write-Host ''
Write-Host 'Restart dedicated server or close/reopen Workbench world after layer change.' -ForegroundColor Yellow
