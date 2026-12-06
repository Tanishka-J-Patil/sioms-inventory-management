param(
    [string]$Preset = "mingw-coverage"
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
Push-Location "$ProjectRoot"

try {
    $WinLibsBin = "C:\Users\HP\AppData\Local\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT_Microsoft.Winget.Source_8wekyb3d8bbwe\mingw64\bin"
    if (Test-Path "$WinLibsBin") {
        $env:PATH = "$WinLibsBin;$env:PATH"
    }

    & "$PSScriptRoot\test.ps1" -Preset "$Preset"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $GcovrCheck = & python -m gcovr --version 2>&1
    if ($LASTEXITCODE -ne 0) {
        Write-Error "gcovr is not installed. Run: pip install gcovr"
        exit 1
    }

    $BuildDir = Join-Path "$ProjectRoot" "build\$Preset"
    Write-Host "Generating gcov/gcovr coverage report from $BuildDir"
    & python -m gcovr `
        --root "$ProjectRoot" `
        --object-directory "$BuildDir" `
        --filter "$ProjectRoot\src\domain" `
        --filter "$ProjectRoot\src\service" `
        --filter "$ProjectRoot\src\repository" `
        --filter "$ProjectRoot\src\util" `
        --filter "$ProjectRoot\src\ui" `
        --gcov-executable "gcov.exe" `
        --branches `
        --txt-metric line
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
finally {
    Pop-Location
}
