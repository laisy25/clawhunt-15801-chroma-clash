# Build and run the native rule tests (Windows, MinGW-w64 g++ 8+ or any C++17 g++).
# Usage:  powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1
#         $env:CHROMA_PATH_TO_GXX = "C:\msys64\mingw64\bin\g++.exe"; powershell -File tools\run_tests.ps1
$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$gxx = $env:CHROMA_PATH_TO_GXX
if (-not $gxx) {
    $cmd = Get-Command g++ -ErrorAction SilentlyContinue
    if (-not $cmd) {
        throw "g++ not found. Set CHROMA_PATH_TO_GXX or add a C++17 g++ to PATH."
    }
    $gxx = $cmd.Source
}

Write-Host "Compiler: $gxx"
& $gxx --version | Select-Object -First 1
& $gxx -std=c++17 -O2 -Wall -Wextra -Wpedantic -DCHROMA_TESTING `
    -static -static-libstdc++ -static-libgcc `
    -I (Join-Path $root "src") `
    (Join-Path $root "src\chroma_core.cpp") `
    (Join-Path $root "tests\chroma_tests.cpp") `
    -o (Join-Path $root "bin\chroma_tests.exe")
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& (Join-Path $root "bin\chroma_tests.exe")
exit $LASTEXITCODE
