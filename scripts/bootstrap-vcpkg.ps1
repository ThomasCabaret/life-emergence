[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$vcpkgRoot = Join-Path $projectRoot 'external\vcpkg'
$vcpkgToolchain = Join-Path $vcpkgRoot 'scripts\buildsystems\vcpkg.cmake'

function Require-Command([string]$Name) {
    if (-not (Get-Command $Name -ErrorAction SilentlyContinue)) {
        throw "Required command '$Name' was not found in PATH."
    }
}

Require-Command git

if (-not (Test-Path $vcpkgToolchain)) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $vcpkgRoot) | Out-Null

    if (Test-Path (Join-Path $projectRoot '.git')) {
        Write-Host 'Initializing the repository vcpkg submodule...'
        & git -C $projectRoot submodule sync --recursive
        if ($LASTEXITCODE -ne 0) { throw 'git submodule sync failed.' }
        & git -C $projectRoot submodule update --init --recursive external/vcpkg
        if ($LASTEXITCODE -ne 0) { throw 'git submodule update failed.' }
    }
    else {
        Write-Host 'No Git working tree detected; cloning official vcpkg...'
        & git clone https://github.com/microsoft/vcpkg.git $vcpkgRoot
        if ($LASTEXITCODE -ne 0) { throw 'vcpkg clone failed.' }
    }
}

$bootstrap = Join-Path $vcpkgRoot 'bootstrap-vcpkg.bat'
if (-not (Test-Path $bootstrap)) {
    throw "vcpkg bootstrap script not found at '$bootstrap'."
}

Write-Host 'Bootstrapping vcpkg (telemetry disabled)...'
& $bootstrap -disableMetrics
if ($LASTEXITCODE -ne 0) { throw 'vcpkg bootstrap failed.' }

Write-Host "vcpkg is ready: $vcpkgRoot"
