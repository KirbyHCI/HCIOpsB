#Requires -Version 5.1
Set-StrictMode -Version Latest

function Get-HCIFactionsBRoot {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ProjectRoot
    )

    $configPath = Join-Path $ProjectRoot 'config\factionsb-root.path'
    if (Test-Path -LiteralPath $configPath) {
        $rel = (Get-Content -LiteralPath $configPath -Raw -Encoding utf8).Trim().TrimStart([char]0xFEFF)
        if ($rel) {
            $candidate = [System.IO.Path]::GetFullPath((Join-Path $ProjectRoot $rel))
            if (Test-Path -LiteralPath $candidate) {
                return $candidate
            }
        }
    }

    $siblingMission = Join-Path (Split-Path -Parent $ProjectRoot) 'HCIMission\hci-factionsb'
    if (Test-Path -LiteralPath $siblingMission) {
        return (Resolve-Path -LiteralPath $siblingMission).Path
    }

    $siblingOps = Join-Path (Split-Path -Parent $ProjectRoot) 'HCIOpsB-factionsb'
    if (Test-Path -LiteralPath $siblingOps) {
        return (Resolve-Path -LiteralPath $siblingOps).Path
    }

    $legacy = Join-Path $ProjectRoot 'hci-factionsb'
    if (Test-Path -LiteralPath $legacy) {
        return (Resolve-Path -LiteralPath $legacy).Path
    }

    throw @"
HCIFactionsB root not found.
Expected sibling: $sibling
Run: .\scripts\Move-HCIFactionsBOutOfOpsB.ps1
"@
}

function Ensure-ProjectJunctionLink {
    param(
        [Parameter(Mandatory = $true)]
        [string]$LinkPath,
        [Parameter(Mandatory = $true)]
        [string]$TargetPath,
        [string]$Title = 'project'
    )

    if (-not (Test-Path -LiteralPath $TargetPath)) {
        throw "Project folder not found for ${Title}: $TargetPath"
    }

    $targetResolved = (Resolve-Path -LiteralPath $TargetPath).Path
    if (Test-Path -LiteralPath $LinkPath) {
        $item = Get-Item -LiteralPath $LinkPath -Force
        if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) {
            $existing = $item.Target
            if ($existing -is [string[]]) { $existing = $existing[0] }
            if ($existing) {
                try { $existing = (Resolve-Path -LiteralPath $existing).Path } catch { $existing = $null }
            }
            if ($existing -eq $targetResolved) {
                return $false
            }
            Remove-Item -LiteralPath $LinkPath -Force
        }
        else {
            Remove-Item -LiteralPath $LinkPath -Recurse -Force
        }
    }

    $parent = Split-Path -Parent $LinkPath
    if (-not (Test-Path -LiteralPath $parent)) {
        New-Item -ItemType Directory -Path $parent -Force | Out-Null
    }

    New-Item -ItemType Junction -Path $LinkPath -Target $targetResolved -Force | Out-Null
    return $true
}

function Sync-HCIFactionsBWorkbenchLinks {
    param(
        [Parameter(Mandatory = $true)]
        [string]$ProjectRoot,
        [string[]]$AddonsDirs = @()
    )

    $factionsRoot = Get-HCIFactionsBRoot -ProjectRoot $ProjectRoot
    $linkName = 'HCIFactionsB_9A7C4D1F3B5F6208'
    $dirs = @(
        (Join-Path $env:USERPROFILE 'Documents\My Games\ArmaReforgerWorkbench\addons')
    ) + $AddonsDirs | Where-Object { $_ -and $_.Trim() } | Select-Object -Unique

    foreach ($addonsDir in $dirs) {
        if (-not (Test-Path -LiteralPath $addonsDir)) { continue }
        $linkPath = Join-Path $addonsDir $linkName
        if (Ensure-ProjectJunctionLink -LinkPath $linkPath -TargetPath $factionsRoot -Title 'HCIFactionsB') {
            Write-Host "Linked HCIFactionsB: $linkPath -> $factionsRoot" -ForegroundColor Green
        }
    }

    return $factionsRoot
}
