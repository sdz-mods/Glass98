$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent
& (Join-Path $PSScriptRoot 'use-toolchain.ps1')
Push-Location (Join-Path $projectRoot 'build')
try {
    & wcl386 -q -bt=nt -l=nt -3r -os '-fe=test-power.exe' "$projectRoot\scripts\test-power.c"
    if ($LASTEXITCODE) { throw 'Power query test build failed' }
    & .\test-power.exe
    if ($LASTEXITCODE) { throw 'Power query test failed' }
} finally { Pop-Location }
