# Builds, tests and packages MatryoshkaV2 for Linux in Docker (Ubuntu 24.04 +
# Qt 6.10.2), then checks the package in a clean ubuntu:24.04 container.
#   deploy-linux\matryoshkav2-<version>-linux-x86_64.tar.gz  (also copied to dist\)
# Only the archive is exported: it holds Linux symlinks that Windows cannot create.
# Usage: .\scripts\deploy-linux.ps1 [-SkipVerify]
param([switch]$SkipVerify)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

Push-Location $root
try {
    if (Test-Path deploy-linux) { Remove-Item -Recurse -Force deploy-linux }
    # docker prints progress on stderr; Windows PowerShell must not treat that as an error.
    $ErrorActionPreference = "Continue"
    docker build -f docker/Dockerfile.linux --target deploy --output type=local,dest=deploy-linux . 2>&1 |
        ForEach-Object { "$_" }
    $code = $LASTEXITCODE
    $ErrorActionPreference = "Stop"
    if ($code -ne 0) { throw "Linux build, tests or bundling failed" }

    if (-not $SkipVerify) {
        $ErrorActionPreference = "Continue"
        docker run --rm -v "${root}\deploy-linux:/pkg:ro" -v "${root}\docker:/scripts:ro" ubuntu:24.04 `
            bash -c "tr -d '\r' < /scripts/verify-linux-package.sh > /tmp/verify.sh && bash /tmp/verify.sh" 2>&1 |
            ForEach-Object { "$_" }
        $code = $LASTEXITCODE
        $ErrorActionPreference = "Stop"
        if ($code -ne 0) { throw "Package verification failed" }
    }

    New-Item -ItemType Directory -Force dist | Out-Null
    Copy-Item deploy-linux\*.tar.gz dist\
    Write-Host "Package: $root\deploy-linux"
}
finally {
    Pop-Location
}
