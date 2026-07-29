param(
    [ValidateSet("Debug", "Release", "RelWithDebInfo", "MinSizeRel")]
    [string]$Configuration = "Release",
    [uint32]$Seed = 5489,
    [string]$Sequence = "011010",
    [int]$FreeZero = 48,
    [int]$FreeOne = 48,
    [uint64]$Steps = 5000,
    [uint64]$ReportEvery = 100,
    [int]$TargetExact = 4,
    [string]$Csv = ""
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$executable = Join-Path $root "build\windows-msvc-x64\$Configuration\TemplateCopyHeadless.exe"

if (-not (Test-Path $executable)) {
    throw "Executable not found: $executable. Build the project first."
}

$arguments = @(
    "--seed", $Seed,
    "--sequence", $Sequence,
    "--free-zero", $FreeZero,
    "--free-one", $FreeOne,
    "--steps", $Steps,
    "--report-every", $ReportEvery,
    "--target-exact", $TargetExact
)

if ($Csv) {
    $arguments += @("--csv", $Csv)
}

& $executable @arguments
exit $LASTEXITCODE
