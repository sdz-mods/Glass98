$ErrorActionPreference = 'Stop'
& "$PSScriptRoot\use-toolchain.ps1"
$output = Join-Path (Split-Path $PSScriptRoot -Parent) 'build\gpu-tests'
New-Item -ItemType Directory -Force -Path $output | Out-Null
Push-Location $output
try {
    & wcl386 -q -bt=nt -l=nt -3r -os "$PSScriptRoot\test-gpu.c" "$PSScriptRoot\..\src\bridge\gpu.c" '-fe=test-gpu.exe' gdi32.lib
    if ($LASTEXITCODE) { throw 'GPU snapshot test build failed' }
    & .\test-gpu.exe
    if ($LASTEXITCODE) { throw 'GPU snapshot test failed' }
} finally { Pop-Location }
