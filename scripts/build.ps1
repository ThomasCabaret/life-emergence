[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Release',
    [switch]$Clean
)

$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path -Parent $PSScriptRoot
Set-Location $projectRoot

if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) {
    throw "CMake was not found in PATH. Close and reopen PowerShell after installing it."
}

& (Join-Path $PSScriptRoot 'bootstrap-vcpkg.ps1')

$buildDirectory = Join-Path $projectRoot 'build\windows-msvc-x64'
if ($Clean -and (Test-Path $buildDirectory)) {
    Remove-Item -Recurse -Force $buildDirectory
}

& cmake --preset windows-msvc-x64
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }

$buildPreset = if ($Configuration -eq 'Debug') { 'windows-debug' } else { 'windows-release' }
& cmake --build --preset $buildPreset
if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }

& ctest --preset $buildPreset
if ($LASTEXITCODE -ne 0) { throw 'Regression test failed.' }

Write-Host "Build complete: build\windows-msvc-x64\$Configuration"
