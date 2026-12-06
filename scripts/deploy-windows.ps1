# Creates the self-contained Windows test/deploy folder deploy-win64\
# (Release build + all Qt/MinGW DLLs, QML modules and plugins) and, from it,
# the release packages in dist\: a portable ZIP and the Inno Setup installer.
# Usage: .\scripts\deploy-windows.ps1 [-SkipBuild] [-SkipPackages] [-DeployDir <dir>] [-DistDir <dir>]
# (the two folder options let a test run package elsewhere than deploy-win64\)
param([switch]$SkipBuild, [switch]$SkipPackages, [string]$DeployDir, [string]$DistDir)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$qtBin = "C:\Qt\6.10.2\mingw_64\bin"
$cmake = "C:\Qt\Tools\CMake_64\bin\cmake.exe"
$env:PATH = "C:\Qt\Tools\mingw1310_64\bin;$qtBin;$env:PATH"

$version = (Select-String -Path "$root\CMakeLists.txt" -Pattern '^\s*VERSION (\d+\.\d+\.\d+)').Matches[0].Groups[1].Value
$build = "$root\build\windows-mingw"
$deploy = if ($DeployDir) { $DeployDir } else { "$root\deploy-win64" }
$dist = if ($DistDir) { $DistDir } else { "$root\dist" }

if (-not $SkipBuild) {
    Push-Location $root
    try {
        & $cmake --preset windows-mingw
        if ($LASTEXITCODE -ne 0) { throw "Configure failed" }
        & $cmake --build --preset windows-mingw --target matryoshkav2
        if ($LASTEXITCODE -ne 0) { throw "Build failed" }
    } finally { Pop-Location }
}

if (Test-Path $deploy) { Remove-Item -Recurse -Force $deploy }
New-Item -ItemType Directory $deploy | Out-Null
Copy-Item "$build\MatryoshkaV2.exe" $deploy

& "$qtBin\windeployqt.exe" --release --compiler-runtime --no-translations `
    --no-system-d3d-compiler --no-opengl-sw --qmldir "$root\qml" "$deploy\MatryoshkaV2.exe"
if ($LASTEXITCODE -ne 0) { throw "windeployqt failed" }

# Without MatryoshkaV2\qmldir (+ qmltypes) next to the exe, loadFromModule()
# cannot resolve the app's own QML module and the app exits silently.
New-Item -ItemType Directory "$deploy\MatryoshkaV2" | Out-Null
Copy-Item "$build\MatryoshkaV2\qmldir", "$build\MatryoshkaV2\matryoshkav2.qmltypes" "$deploy\MatryoshkaV2"

# MediaInfoLib is loaded at run time from next to the exe (MediaInfoReader).
Copy-Item "$root\third_party\mediainfo\windows\MediaInfo.dll" $deploy
# libmpv (integrated player), also loaded at run time. Too large for git, so it
# is downloaded (pinned version, SHA-256 checked) when missing.
& "$PSScriptRoot\fetch-libmpv.ps1"
Copy-Item "$root\third_party\mpv\windows\libmpv-2.dll" $deploy

(Get-Content "$root\packaging\README-windows.txt" -Raw).Replace("@VERSION@", $version) |
    Set-Content -Encoding utf8 "$deploy\README.txt"
Copy-Item "$root\LICENSE" "$deploy\LICENSE.txt"
# Built by scripts\build-user-guide.ps1 and kept in git.
Copy-Item "$root\docs\user-guide\MatryoshkaV2-User-Guide.pdf" $deploy
New-Item -ItemType Directory "$deploy\LICENSES" | Out-Null
Copy-Item "$root\packaging\LICENSES\*" "$deploy\LICENSES"
Copy-Item "$root\resources\fonts\OFL-*.txt" "$deploy\LICENSES"
Copy-Item "$root\third_party\mediainfo\LICENSE.html" "$deploy\LICENSES\MediaInfo-LICENSE.html"
Copy-Item "$root\third_party\miniz\LICENSE" "$deploy\LICENSES\miniz-LICENSE.txt"
Copy-Item "$root\third_party\mpv\README.md" "$deploy\LICENSES\mpv-NOTICE.txt"
Write-Host "Deploy folder: $deploy"

if ($SkipPackages) { return }
New-Item -ItemType Directory -Force $dist | Out-Null

$zip = "$dist\MatryoshkaV2-$version-win64.zip"
if (Test-Path $zip) { Remove-Item $zip }
# Windows' tar (bsdtar) handles long paths, unlike Compress-Archive. The ZIP
# gets one top folder, so unzipping never scatters files.
$stage = "$env:TEMP\matryoshkav2-zip"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
New-Item -ItemType Directory $stage | Out-Null
$top = "MatryoshkaV2-$version"
cmd /c mklink /J "$stage\$top" "$deploy" | Out-Null
try {
    tar.exe -a -c -f $zip -C $stage $top
    if ($LASTEXITCODE -ne 0) { throw "ZIP failed" }
} finally { cmd /c rmdir "$stage\$top"; Remove-Item -Recurse -Force $stage }
Write-Host "Portable ZIP: $zip"

# Inno Setup 6 (winget install JRSoftware.InnoSetup) installs per user or system-wide.
$iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
          "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
          "$env:ProgramFiles\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw "Inno Setup 6 not found (winget install --id JRSoftware.InnoSetup -e)" }
& $iscc /Q "/DAppVersion=$version" "/DSourceDir=$deploy" "/DOutputDir=$dist" "/DRepoDir=$root" `
    "$root\packaging\windows\matryoshkav2.iss"
if ($LASTEXITCODE -ne 0) { throw "Installer build failed" }
Write-Host "Installer: $dist\MatryoshkaV2-$version-setup.exe"
