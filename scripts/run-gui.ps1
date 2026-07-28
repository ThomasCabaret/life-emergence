[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [uint32]$Seed = 5489
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $projectRoot "build\windows-msvc-x64\$Configuration\ParticleLife.exe"

if (-not (Test-Path $exe)) {
    throw "Executable not found: $exe. Run .\scripts\build.ps1 first."
}

& $exe --seed $Seed
exit $LASTEXITCODE
