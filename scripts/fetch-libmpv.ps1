# Downloads the pinned libmpv build for Windows (shinchiro/mpv-winbuild-cmake)
# into third_party\mpv\windows\libmpv-2.dll. The DLL (~115 MB) is too large for
# the repository, so the build and scripts\deploy-windows.ps1 fetch it on demand.
# The headers in third_party\mpv\include come from the same archive.
# Usage: .\scripts\fetch-libmpv.ps1 [-Force]
#
# To update: pick a newer "mpv-dev-x86_64-<date>-git-<hash>.7z" (generic x86-64,
# not the -v3 one), put its URL and SHA-256 below and copy its include\mpv\*.h
# to third_party\mpv\include\mpv.
param([switch]$Force)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$url = "https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/20261111/mpv-dev-x86_64-20261111-git-bcde6b93cc.7z"
$sha256 = "273c079b11ea5575822f972756f4c9a71149a5c10130353abeb8586738938452"
$target = "$root\third_party\mpv\windows\libmpv-2.dll"

if ((Test-Path $target) -and -not $Force) {
    Write-Host "libmpv already present: $target"
    return
}

$work = Join-Path ([IO.Path]::GetTempPath()) ("matryoshka-libmpv-" + [Guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory $work | Out-Null
try {
    $archive = "$work\mpv-dev.7z"
    Write-Host "Downloading $url"
    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
    $ProgressPreference = "SilentlyContinue"   # Invoke-WebRequest is very slow with the progress bar
    Invoke-WebRequest -Uri $url -OutFile $archive -UseBasicParsing
    $actual = (Get-FileHash -Algorithm SHA256 $archive).Hash.ToLowerInvariant()
    if ($actual -ne $sha256) { throw "SHA-256 mismatch for the libmpv archive: $actual" }

    # Windows' own tar (bsdtar/libarchive) reads 7z archives.
    New-Item -ItemType Directory "$work\x" | Out-Null
    & "$env:SystemRoot\System32\tar.exe" -xf $archive -C "$work\x" libmpv-2.dll
    if ($LASTEXITCODE -ne 0) { throw "Could not unpack the libmpv archive" }
    New-Item -ItemType Directory -Force (Split-Path $target) | Out-Null
    Copy-Item "$work\x\libmpv-2.dll" $target -Force
    Write-Host "libmpv: $target"
} finally {
    Remove-Item -Recurse -Force $work -ErrorAction SilentlyContinue
}
