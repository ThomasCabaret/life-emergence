[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [uint32]$Seed = 5489,
    [uint64]$Steps = 10000
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $projectRoot "build\windows-msvc-x64\$Configuration\ParticleLifeHeadless.exe"

if (-not (Test-Path $exe)) {
    throw "Executable not found: $exe. Run .\scripts\build.ps1 first."
}

& $exe --seed $Seed --steps $Steps --initial-f 600 --initial-a 1 --metrics metrics.csv --metrics-every 100
exit $LASTEXITCODE
