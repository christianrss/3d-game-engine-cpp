param(
    [ValidateSet("OPENGL", "VULKAN", "D3D12")]
    [string]$Backend = "OPENGL",
    [string]$Config = "Release",
    [string]$VcpkgRoot = $env:VCPKG_ROOT
)

$ErrorActionPreference = "Stop"

if (-not $VcpkgRoot) {
    $VcpkgRoot = "D:\projects\chris-ai-game-object-detection\vcpkg"
}

$vsDevCmd = "D:\Program Files\Microsoft Visual Studio\18\Community\Common7\Tools\VsDevCmd.bat"
$cmake = "C:\Program Files\CMake\bin\cmake.exe"
$buildDir = Join-Path $PSScriptRoot "..\build\msvc-vs" | Resolve-Path -ErrorAction SilentlyContinue
if (-not $buildDir) {
    $buildDir = Join-Path $PSScriptRoot "..\build\msvc-vs"
}

$sourceDir = Join-Path $PSScriptRoot ".."

cmd /c "call `"$vsDevCmd`" -arch=amd64 >nul && set VCPKG_ROOT=$VcpkgRoot && `"$cmake`" -G `"Visual Studio 18 2026`" -A x64 -S `"$sourceDir`" -B `"$buildDir`" -DCMAKE_TOOLCHAIN_FILE=$VcpkgRoot\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows -DENGINE_BACKEND=$Backend && `"$cmake`" --build `"$buildDir`" --config $Config -j 8"

Write-Host "Executavel: $buildDir\game\moon\$Config\moon_ops.exe"
