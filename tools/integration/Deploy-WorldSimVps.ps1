#Requires -Version 5.1
<#
.SYNOPSIS
  Deploy HCIOpsB worldsim service to VPS (systemd + uvicorn + nginx route).

.EXAMPLE
  .\tools\integration\Deploy-WorldSimVps.ps1
#>
[CmdletBinding()]
param(
    [string]$PathsFile = '',
    [switch]$SkipNginx
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$scriptRoot = if ($PSScriptRoot) { $PSScriptRoot } else { Split-Path -Parent $MyInvocation.MyCommand.Path }
if (-not $PathsFile) {
    $PathsFile = Join-Path $scriptRoot 'vps.paths.json'
}

$RepoRoot = Resolve-Path (Join-Path $scriptRoot '..\..')
. (Join-Path $scriptRoot 'VpsCommon.ps1')

$cfg = Get-HobVpsConfig -PathsFile $PathsFile
$serviceRoot = Join-Path $RepoRoot 'services\worldsim'
$deployRoot = Join-Path $scriptRoot 'deploy'

$remoteRoot = '/opt/worldsim'
$remoteData = '/data/worldsim'
$port = if ($cfg.worldsimPort) { [int]$cfg.worldsimPort } else { 8795 }

if (-not (Test-Path $serviceRoot)) {
    throw "Missing $serviceRoot"
}

Write-Host '=== Package worldsim ===' -ForegroundColor Cyan
$staging = Join-Path $env:TEMP 'worldsim-deploy'
if (Test-Path $staging) { Remove-Item $staging -Recurse -Force }
New-Item -ItemType Directory -Path $staging -Force | Out-Null
Copy-Item -Path (Join-Path $serviceRoot 'app') -Destination (Join-Path $staging 'app') -Recurse
Copy-Item -Path (Join-Path $serviceRoot 'web') -Destination (Join-Path $staging 'web') -Recurse
Copy-Item -Path (Join-Path $serviceRoot 'requirements.txt') -Destination $staging

$tarPath = Join-Path $env:TEMP 'worldsim.tgz'
if (Test-Path $tarPath) { Remove-Item $tarPath -Force }
& tar -czf $tarPath -C $staging .

Write-Host '=== Upload service files ===' -ForegroundColor Cyan
Invoke-HobVpsScp -Config $cfg -LocalPath $tarPath -RemotePath "$remoteRoot.tgz"
Invoke-HobVpsScp -Config $cfg -LocalPath (Join-Path $deployRoot 'worldsim.service') -RemotePath '/etc/systemd/system/worldsim.service'

if (-not $SkipNginx) {
    Invoke-HobVpsScp -Config $cfg -LocalPath (Join-Path $deployRoot 'nginx-worldsim-snippet.conf') -RemotePath '/etc/nginx/snippets/worldsim-snippet.conf'
}

$publicBase = if ($cfg.publicBaseUrl) { $cfg.publicBaseUrl.TrimEnd('/') } else { 'https://hitcorp-intl.com' }

$setupCmd = @"
set -e
mkdir -p $remoteRoot $remoteData
tar -xzf $remoteRoot.tgz -C $remoteRoot
if [ ! -f $remoteRoot/.env ]; then
  TOKEN=`$(python3 - <<'PY'
import secrets
print(secrets.token_hex(32))
PY
)
  cat > $remoteRoot/.env <<EOF
HOB_WORLDSIM_TOKEN=`$TOKEN
WORLDSIM_DB_PATH=$remoteData/worldsim.db
WORLDSIM_TICK_SECONDS=1.0
EOF
fi
python3 -m venv $remoteRoot/venv
$remoteRoot/venv/bin/pip install -q -r $remoteRoot/requirements.txt
systemctl daemon-reload
systemctl enable worldsim
systemctl restart worldsim
sleep 2
systemctl is-active worldsim
curl -s http://127.0.0.1:$port/health
"@ -replace "`r`n", "`n" -replace "`r", "`n"

Invoke-HobVpsSsh -Config $cfg -RemoteCommand $setupCmd

if (-not $SkipNginx) {
    $nginxCmd = @"
set -e
python3 - <<'PY'
from pathlib import Path

p = Path('/etc/nginx/sites-enabled/hci_bridge')
if p.exists():
    text = p.read_text()
    include_line = '    include /etc/nginx/snippets/worldsim-snippet.conf;'

    def ensure_after(marker: str, body: str) -> str:
        pos = body.find(marker)
        if pos == -1:
            return body
        line_end = body.find('\n', pos)
        if line_end == -1:
            return body
        # Check if include already exists in this server block.
        block_start = body.rfind('server {', 0, pos)
        block_end = body.find('}', pos)
        if block_start != -1 and block_end != -1:
            block = body[block_start:block_end]
            if 'worldsim-snippet.conf' in block:
                return body
        return body[:line_end + 1] + include_line + '\n' + body[line_end + 1:]

    text = ensure_after('listen 80;', text)
    text = ensure_after('listen 443 ssl;', text)
    p.write_text(text)
PY
if [ -f /etc/nginx/sites-enabled/hci_bridge ]; then
  nginx -t
  systemctl reload nginx
fi
"@ -replace "`r`n", "`n" -replace "`r", "`n"
    Invoke-HobVpsSsh -Config $cfg -RemoteCommand $nginxCmd
}

Write-Host ''
Write-Host "Done: worldsim active on port $port" -ForegroundColor Green
Write-Host "Health (public): $publicBase/v1/worldsim/health" -ForegroundColor DarkGray
Write-Host "Dashboard:       $publicBase/worldsim" -ForegroundColor DarkGray
Write-Host "Token file:      $remoteRoot/.env (HOB_WORLDSIM_TOKEN)" -ForegroundColor DarkGray
