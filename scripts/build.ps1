param(
    [string]$Preset = "mingw-debug"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
Push-Location "$ProjectRoot"

try {
    $WinLibsBin = "C:\Users\HP\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
    if (Test-Path "$WinLibsBin") {
        $env:PATH = "$WinLibsBin;$env:PATH"
    }

    Write-Host "Configuring CMake preset: $Preset"
    cmake --preset "$Preset"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    Write-Host "Building CMake preset: $Preset"
    cmake --build --preset "$Preset"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
finally {
    Pop-Location
}
