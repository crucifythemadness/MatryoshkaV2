# Builds docs\user-guide\MatryoshkaV2-User-Guide.pdf from the Markdown guide:
# Python-Markdown (pinned, in a venv under build\, nothing installed globally)
# makes a print-styled HTML page, and Edge (headless) prints it to PDF.
# Usage: .\scripts\build-user-guide.ps1
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$guide = "$root\docs\user-guide\MatryoshkaV2-User-Guide.md"
$pdf = "$root\docs\user-guide\MatryoshkaV2-User-Guide.pdf"
$venv = "$root\build\guide-venv"
$html = "$root\build\guide\MatryoshkaV2-User-Guide.html"

if (-not (Test-Path "$venv\Scripts\python.exe")) {
    python -m venv $venv
    if ($LASTEXITCODE -ne 0) { throw "Creating the venv failed" }
    & "$venv\Scripts\python.exe" -m pip install --quiet "markdown==3.7"
    if ($LASTEXITCODE -ne 0) { throw "Installing Python-Markdown failed" }
}

New-Item -ItemType Directory -Force (Split-Path $html) | Out-Null
& "$venv\Scripts\python.exe" -I "$PSScriptRoot\user-guide-html.py" $guide $html
if ($LASTEXITCODE -ne 0) { throw "HTML conversion failed" }

$edge = @("${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe",
          "$env:ProgramFiles\Microsoft\Edge\Application\msedge.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $edge) { throw "Microsoft Edge not found" }
if (Test-Path $pdf) { Remove-Item $pdf }
# A separate profile keeps the headless run away from the user's Edge session.
$profileDir = "$root\build\guide\edge-profile"
$url = ([System.Uri]$html).AbsoluteUri
$p = Start-Process -FilePath $edge -PassThru -Wait -WindowStyle Hidden -ArgumentList @(
    "--headless=new", "--disable-gpu", "--no-first-run", "--user-data-dir=`"$profileDir`"",
    "--no-pdf-header-footer", "--print-to-pdf=`"$pdf`"", $url)
if (-not (Test-Path $pdf)) { throw "Edge did not write the PDF (exit $($p.ExitCode))" }
Write-Host "User guide: $pdf ($([math]::Round((Get-Item $pdf).Length / 1MB, 1)) MB)"
