param(
    [string]$Preset = "mingw-release",
    [int]$Port = 8080,
    [string]$DataDir = ""
)

$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
Push-Location "$ProjectRoot"

try {
    & "$PSScriptRoot\build.ps1" -Preset "$Preset"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

    $ResolvedData = if ([string]::IsNullOrWhiteSpace($DataDir)) {
        Join-Path "$ProjectRoot" "data"
    } else {
        "$DataDir"
    }
    $WebDir = Join-Path "$ProjectRoot" "web"
    $ExePath = Join-Path "$ProjectRoot" "build\$Preset\sioms_web.exe"

    if (-not (Test-Path "$ExePath")) {
        Write-Error "sioms_web.exe not found at $ExePath"
        exit 1
    }

    Write-Host "Starting SIOMS Web UI at http://localhost:$Port"
    Write-Host "Press Ctrl+C to stop the server."
    & "$ExePath" "$ResolvedData" "$Port" "$WebDir"
}
finally {
    Pop-Location
}
