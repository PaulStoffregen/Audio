param(
    [ValidateSet("all", "native", "renode", "hil")]
    [string]$Suite = "all",
    [string]$Port
)

$ErrorActionPreference = "Stop"
$ProjectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$Python = Join-Path $ProjectRoot ".venv\Scripts\python.exe"
$Pio = Join-Path $ProjectRoot ".venv\Scripts\pio.exe"

if (-not (Test-Path $Pio)) {
    throw "Run tests/scripts/bootstrap.ps1 first."
}

Push-Location $ProjectRoot
try {
    if ($Suite -in @("all", "native")) {
        & $Pio run -e native -t test
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    if ($Suite -in @("all", "renode")) {
        & $Python tests/scripts/run_renode_test.py
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
    if ($Suite -eq "hil") {
        $HilArguments = @("tests/scripts/run_hil_test.py")
        if ($Port) { $HilArguments += @("--port", $Port) }
        & $Python @HilArguments
        if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    }
} finally {
    Pop-Location
}