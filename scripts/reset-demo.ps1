$ErrorActionPreference = "Stop"
$ProjectRoot = Split-Path -Parent $PSScriptRoot
$DataDir = Join-Path "$ProjectRoot" "data"
$SeedDir = Join-Path "$DataDir" "seed"

if (-not (Test-Path "$SeedDir")) {
    Write-Error "Seed directory not found: $SeedDir"
    exit 1
}

Get-ChildItem -Path "$DataDir" -Filter "*.csv" -File -ErrorAction SilentlyContinue | ForEach-Object {
    Remove-Item -Force "$($_.FullName)"
}
Get-ChildItem -Path "$DataDir" -Filter "*.log" -File -ErrorAction SilentlyContinue | ForEach-Object {
    Remove-Item -Force "$($_.FullName)"
}

Get-ChildItem -Path "$SeedDir" -Filter "*.csv" -File | ForEach-Object {
    Copy-Item -Force "$($_.FullName)" (Join-Path "$DataDir" "$($_.Name)")
}

Write-Host "Demo dataset restored from $SeedDir into $DataDir (30 products, 5 suppliers, 10 customers)."
Write-Host "Default admin (admin / admin123) will be seeded on next launch with forced password change."
