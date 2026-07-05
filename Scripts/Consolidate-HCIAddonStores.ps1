#Requires -Version 5.1
<#
.SYNOPSIS
    Point every Reforger addon search path at E:\ReforgerAddons\addons (single copy on disk).

.DESCRIPTION
    - Merges unique mod folders from orphan Documents stores into the primary E: store
    - Moves never-load mods from orphans into E:\ReforgerAddons\_quarantine\off-playtest
    - Junctions client, Workbench, server, and HCIOpsB profile addon folders to E:
    - Optionally clears stale resourceDatabase.rdb caches

.EXAMPLE
    .\Scripts\Consolidate-HCIAddonStores.ps1
    .\Scripts\Consolidate-HCIAddonStores.ps1 -ClearCache
#>
[CmdletBinding()]
param(
    [switch]$ClearCache,
    [switch]$SkipMerge
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$ScriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $ScriptRoot 'HCIPlaytestCommon.ps1')

$proc = Get-Process -Name 'ArmaReforgerWorkbench', 'ArmaReforgerServer', 'ArmaReforgerSteam' -ErrorAction SilentlyContinue
if ($proc) {
    Write-Host 'WARNING: Close Workbench / Reforger / Server before consolidating.' -ForegroundColor Yellow
    Write-Host "  Running process(es): $(@($proc | Select-Object -ExpandProperty Name -Unique) -join ', ')" -ForegroundColor Yellow
}

Consolidate-HCIAddonStores -ClearCache:$ClearCache -SkipMerge:$SkipMerge
