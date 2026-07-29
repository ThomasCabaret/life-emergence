param(
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Configuration = "Release",
    [uint32]$Seed = 5489
)

$ErrorActionPreference = "Stop"
$repositoryRoot = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $repositoryRoot "build\windows-msvc-x64\$Configuration\TemplateCopyDemo.exe"

if (-not (Test-Path $executable)) {
    throw "TemplateCopyDemo.exe was not found. Build first with: cmake --build --preset windows-release"
}

& $executable --seed $Seed
exit $LASTEXITCODE
