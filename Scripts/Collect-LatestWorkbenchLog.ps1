param(
	[string]$OutFile = "E:\Workspace\HCIOpsB\logs\workbench-latest-script.log",
	[int]$TailLines = 250
)

$logsRoot = Join-Path $env:USERPROFILE "Documents\My Games\ArmaReforgerWorkbench\logs"
if (-not (Test-Path $logsRoot)) {
	Write-Error "Workbench logs folder not found: $logsRoot"
	exit 1
}

$latestDir = Get-ChildItem -Path $logsRoot -Directory | Sort-Object LastWriteTime -Descending | Select-Object -First 1
if (-not $latestDir) {
	Write-Error "No Workbench log directories found in $logsRoot"
	exit 1
}

$src = Join-Path $latestDir.FullName "script.log"
if (-not (Test-Path $src)) {
	Write-Error "No script.log in latest directory: $($latestDir.FullName)"
	exit 1
}

$outDir = Split-Path -Parent $OutFile
if (-not (Test-Path $outDir)) {
	New-Item -Path $outDir -ItemType Directory -Force | Out-Null
}

Copy-Item -Path $src -Destination $OutFile -Force
Write-Host "Copied full log to: $OutFile"

Write-Host ""
Write-Host "---- Tail ($TailLines lines) ----"
Get-Content -Path $OutFile | Select-Object -Last $TailLines
