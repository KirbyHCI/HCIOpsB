#Requires -Version 5.1
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'HCIOpsBPlaytestCommon.ps1')

$primary = Get-HCIPrimaryAddonsDir
$cfg = Get-HCIAddonsPathsConfig -ScriptRoot $PSScriptRoot
$serverIds = @(Get-HCIOpsBPlaytestLaunchModIds | Sort-Object)
$neverLoad = @(Get-HCIPlaytestNeverLoadModIds)
$compileIds = @(Read-HCIOpsBModIdList -Path (Join-Path $PSScriptRoot '..\presets\mods.factionsb-compile.txt') | Sort-Object)
$allowIds = @($serverIds + $compileIds | Select-Object -Unique | Sort-Object)

Write-Host ''
Write-Host '=== E: ADDON STORE AUDIT ===' -ForegroundColor Cyan
Write-Host "primaryAddonsDir: $primary"
Write-Host "mods.paths.json downloadDir: $($cfg.DownloadDir)"
Write-Host ''

Write-Host '=== JUNCTIONS (Documents -> E:) ===' -ForegroundColor Cyan
foreach ($p in Get-HCIPlaytestAddonJunctionLinkPaths) {
    if (-not (Test-Path -LiteralPath $p)) {
        Write-Host "  MISSING PATH: $p" -ForegroundColor Yellow
        continue
    }
    $item = Get-Item -LiteralPath $p -Force
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
        $target = (($item | Select-Object -ExpandProperty Target) -join '; ').TrimEnd('\')
        $ok = ($target -replace '\\$','') -eq ($primary -replace '\\$','')
        $color = if ($ok) { 'Green' } else { 'Red' }
        Write-Host "  $p" -ForegroundColor $color
        Write-Host "    -> $target"
    }
    else {
        Write-Host "  BAD (regular folder): $p" -ForegroundColor Red
    }
}
Write-Host ''

Write-Host '=== ORPHAN / LEGACY STORES ===' -ForegroundColor Cyan
$orphans = @(Get-HCIOrphanAddonStorePaths -PrimaryAddonsDir $primary)
if ($orphans.Count -eq 0) { Write-Host '  No orphan addon paths' -ForegroundColor Green }
else { $orphans | ForEach-Object { Write-Host "  ORPHAN: $_" -ForegroundColor Red } }
foreach ($extra in @('C:\ReforgerAddons\addons')) {
    if ((Test-Path -LiteralPath $extra) -and ((Resolve-Path -LiteralPath $extra).Path -ne (Resolve-Path -LiteralPath $primary).Path)) {
        $count = (Get-ChildItem -LiteralPath $extra -Directory -ErrorAction SilentlyContinue).Count
        Write-Host "  Legacy store: $extra ($count folders)" -ForegroundColor Yellow
    }
}
Write-Host ''

$folders = @(Get-ChildItem -LiteralPath $primary -Directory -ErrorAction SilentlyContinue)
Write-Host "=== DISK: $($folders.Count) folders on E:\ReforgerAddons\addons ===" -ForegroundColor Cyan
Write-Host "Server/join -addons: $($serverIds.Count) mods"
Write-Host "Allowlist (+ compile-only): $($allowIds.Count) mods"
Write-Host ''

function Get-ModDisplayName {
    param([string]$Path, [string]$FolderName)
    $sd = Join-Path $Path 'ServerData.json'
    if (Test-Path -LiteralPath $sd) {
        try { return (Get-Content -LiteralPath $sd -Raw | ConvertFrom-Json).name } catch { }
    }
    return $FolderName
}

$diskIds = @{}
$extras = @()
$neverOnDisk = @()
$missingServer = @()

foreach ($f in $folders) {
    $id = Get-HCIAddonFolderModId -FolderPath $f.FullName -FolderName $f.Name
    if ($id) { $diskIds[$id] = $f.Name }
    $isLocalDeploy = $f.Name -match '^(HCIOpsB|HCIFactionsB)_'
    $inAllow = $id -and ($allowIds -contains $id)
    $inNever = $id -and ($neverLoad -contains $id)
    $name = Get-ModDisplayName -Path $f.FullName -FolderName $f.Name
    if ($inNever) {
        $neverOnDisk += [pscustomobject]@{ Id = $id; Name = $name; Folder = $f.Name }
    }
    elseif (-not $inAllow -and -not $isLocalDeploy) {
        $extras += [pscustomobject]@{ Id = $id; Name = $name; Folder = $f.Name }
    }
}

foreach ($id in $serverIds) {
    if (-not $diskIds.ContainsKey($id)) { $missingServer += $id }
}

if ($missingServer.Count -eq 0) {
    Write-Host 'All server -addons IDs have folders on E:' -ForegroundColor Green
}
else {
    Write-Host "MISSING from E: ($($missingServer.Count)):" -ForegroundColor Red
    $missingServer | ForEach-Object { Write-Host "  $_" }
}
Write-Host ''

if ($neverOnDisk.Count -eq 0) {
    Write-Host 'No never-load mods on disk' -ForegroundColor Green
}
else {
    Write-Host ('NEVER-LOAD still on disk ({0}) - Workbench F5 loads ALL folders:' -f $neverOnDisk.Count) -ForegroundColor Red
    $neverOnDisk | Sort-Object Id | ForEach-Object { Write-Host "  $($_.Id)  $($_.Name)" }
}
Write-Host ''

if ($extras.Count -eq 0) {
    Write-Host 'No extra non-allowlist folders' -ForegroundColor Green
}
else {
    Write-Host "EXTRA on disk ($($extras.Count)):" -ForegroundColor Yellow
    $extras | Sort-Object Id | ForEach-Object { Write-Host "  $($_.Id)  $($_.Name)" }
}
Write-Host ''

Write-Host '=== LOCAL PROJECTS (Workbench always loads) ===' -ForegroundColor Cyan
@(
    @{ Path = 'E:\Workspace\HCIOpsB'; Id = '8F3C91D4A6B27E50'; Name = 'HCIOpsB' }
    @{ Path = 'E:\Workspace\HCIMission\hci-factionsb'; Id = '9A7C4D1F3B5F6208'; Name = 'HCIFactionsB' }
) | ForEach-Object {
    $ok = Test-Path -LiteralPath $_.Path
    $c = if ($ok) { 'Green' } else { 'Red' }
    Write-Host "  $($_.Name) ($($_.Id))  $($_.Path)  exists=$ok" -ForegroundColor $c
}

# HCIOpsB deploy copy on E:
$hcioDeploy = Get-ChildItem -LiteralPath $primary -Directory -Filter 'HCIOpsB_*' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($hcioDeploy) {
    Write-Host "  HCIOpsB deploy copy: $($hcioDeploy.Name)" -ForegroundColor DarkGray
}
Write-Host ''

Write-Host '=== addon.gproj vs server -addons ===' -ForegroundColor Cyan
$gproj = Get-Content (Join-Path (Split-Path -Parent $PSScriptRoot) 'addon.gproj') -Raw
$gprojIds = @([regex]::Matches($gproj, '"(?<id>[0-9A-F]{16})"') | ForEach-Object { $_.Groups['id'].Value } | Sort-Object -Unique)
$onlyGproj = @($gprojIds | Where-Object { $serverIds -notcontains $_ })
$onlyPreset = @($serverIds | Where-Object { $gprojIds -notcontains $_ -and $_ -ne '8F3C91D4A6B27E50' })
Write-Host "gproj deps: $($gprojIds.Count)  |  server -addons: $($serverIds.Count)"
if ($onlyGproj.Count) {
    Write-Host "In gproj only (compile deps, may not be in -addons):" -ForegroundColor Yellow
    $onlyGproj | ForEach-Object { Write-Host "  $_" }
}
if ($onlyPreset.Count) {
    Write-Host 'In -addons but not gproj (runtime-only workshop):' -ForegroundColor Yellow
    $onlyPreset | ForEach-Object { Write-Host ('  {0}' -f $_) }
}
Write-Host ''

Write-Host ('=== SERVER -ADDONS LIST ({0}) ===' -f $serverIds.Count) -ForegroundColor Cyan
$i = 0
foreach ($id in $serverIds) {
    $i++
    $folder = $diskIds[$id]
    $name = if ($folder) { Get-ModDisplayName -Path (Join-Path $primary $folder) -FolderName $folder } else { 'MISSING' }
    Write-Host ('{0,3}. {1}  {2}' -f $i, $id, $name)
}
Write-Host ''
Write-Host ('Workbench F5 loads: ALL {0} E: folders + HCIOpsB + HCIFactionsB source + Steam vanilla' -f $folders.Count) -ForegroundColor DarkGray
Write-Host ''
