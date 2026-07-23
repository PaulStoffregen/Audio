$ErrorActionPreference = "Stop"

$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$Venv = Join-Path $ProjectRoot ".venv"

if (-not (Test-Path $Venv)) {
    if (Get-Command py -ErrorAction SilentlyContinue) {
        & py -3 -m venv $Venv
    } else {
        & python -m venv $Venv
    }
}

$Python = Join-Path $Venv "Scripts\python.exe"

& $Python -m pip install --upgrade pip
& $Python -m pip install -r (Join-Path $ProjectRoot "tests\requirements.txt")
& $Python (Join-Path $ProjectRoot "tests\scripts\install_renode.py")

Write-Host "Test environment ready at $Venv"