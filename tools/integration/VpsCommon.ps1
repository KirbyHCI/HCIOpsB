function Expand-HobUserPath([string]$Path) {
    if ($Path -match '%USERPROFILE%') {
        return $Path.Replace('%USERPROFILE%', $env:USERPROFILE)
    }
    return $Path
}

function Get-HobVpsConfig([string]$PathsFile) {
    if (-not (Test-Path $PathsFile)) {
        $example = Join-Path (Split-Path $PathsFile -Parent) 'vps.paths.example.json'
        Copy-Item -LiteralPath $example -Destination $PathsFile
        throw "Created $PathsFile from example. Fill VPS values and rerun."
    }
    return (Get-Content -LiteralPath $PathsFile -Raw -Encoding UTF8 | ConvertFrom-Json)
}

function Get-HobSshTarget($Config) {
    if (-not $Config.vpsHost) {
        throw 'vpsHost missing in vps.paths.json'
    }
    if ($Config.vpsUser) {
        return "$($Config.vpsUser)@$($Config.vpsHost)"
    }
    return $Config.vpsHost
}

function Get-HobSshIdentity($Config) {
    $identity = Expand-HobUserPath $Config.sshIdentityFile
    if ($identity -and (Test-Path $identity)) {
        return $identity
    }
    return $null
}

function Invoke-HobVpsSsh($Config, [string]$RemoteCommand) {
    $target = Get-HobSshTarget $Config
    $identity = Get-HobSshIdentity $Config
    $port = if ($Config.vpsSshPort) { $Config.vpsSshPort } else { 22 }
    $args = @('-p', $port, '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=12', '-o', 'StrictHostKeyChecking=accept-new')
    if ($identity) { $args += @('-i', $identity) }
    $args += @($target, $RemoteCommand)
    & ssh @args
}

function Invoke-HobVpsScp($Config, [string]$LocalPath, [string]$RemotePath, [switch]$Recurse) {
    $target = Get-HobSshTarget $Config
    $identity = Get-HobSshIdentity $Config
    $port = if ($Config.vpsSshPort) { $Config.vpsSshPort } else { 22 }
    $args = @('-P', $port, '-o', 'BatchMode=yes', '-o', 'ConnectTimeout=12', '-o', 'StrictHostKeyChecking=accept-new')
    if ($Recurse) { $args += '-r' }
    if ($identity) { $args += @('-i', $identity) }
    $args += @($LocalPath, "${target}:$RemotePath")
    & scp @args
}
