<#
  Build, test and package Virtual ATEM Studio on Windows 11 (white paper 11.1, 11.2, 14.1).
  Produces dist\VirtualATEMStudio-Setup-x64.msi and dist\VirtualATEMStudio-Setup-x64.exe

  Prerequisites (installed by .github/workflows/release.yml on CI):
    - Visual Studio 2022 Build Tools (MSVC x64), CMake >= 3.21, Ninja
    - Qt 6.5+ msvc2019_64           (env QT_ROOT, e.g. C:\Qt\6.7.3\msvc2019_64)
    - GStreamer 1.24 MSVC x86_64 runtime + development  (env GSTREAMER_1_0_ROOT_MSVC_X86_64)
    - WiX Toolset v5: dotnet tool install --global wix
  Optional code signing (never commit keys): env VAS_SIGN_PFX (path) + VAS_SIGN_PASSWORD
#>
param([string]$Version = "1.2.0")
$ErrorActionPreference = "Stop"
$PSNativeCommandUseErrorActionPreference = $true   # stop at the first failing tool (cmake, ctest, wix…)
$Root  = Split-Path -Parent $PSScriptRoot
$Build = Join-Path $Root "build-win"
$Stage = Join-Path $Root "stage"
$Dist  = Join-Path $Root "dist"
$Gst   = $env:GSTREAMER_1_0_ROOT_MSVC_X86_64
if (-not $Gst) { throw "GSTREAMER_1_0_ROOT_MSVC_X86_64 is not set" }
if (-not $env:QT_ROOT) { throw "QT_ROOT is not set" }

$Gst = $Gst.TrimEnd('\')
$env:PKG_CONFIG_PATH = Join-Path $Gst "lib\pkgconfig"
if (-not (Test-Path (Join-Path $env:PKG_CONFIG_PATH "gstreamer-1.0.pc"))) {
  throw "gstreamer-1.0.pc not found in $env:PKG_CONFIG_PATH (is the GStreamer *development* package installed?)"
}
$PkgConfig = Join-Path $Gst "bin\pkg-config.exe"
if (-not (Test-Path $PkgConfig)) {
  # Some GStreamer SDKs ship without pkg-config: use pkgconfiglite.
  choco install -y --no-progress pkgconfiglite | Out-Null
  $PkgConfig = "C:\ProgramData\chocolatey\lib\pkgconfiglite\tools\pkg-config-lite-0.28-1\bin\pkg-config.exe"
  if (-not (Test-Path $PkgConfig)) { $PkgConfig = (Get-Command pkg-config.exe).Source }
}
Write-Host "pkg-config: $PkgConfig"
Write-Host "PKG_CONFIG_PATH: $env:PKG_CONFIG_PATH"
& $PkgConfig --modversion gstreamer-1.0 gstreamer-app-1.0 gstreamer-video-1.0
$env:PATH = "$(Join-Path $Gst 'bin');$(Join-Path $env:QT_ROOT 'bin');$env:PATH"

cmake -S $Root -B $Build -G Ninja -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=$env:QT_ROOT" `
      "-DPKG_CONFIG_EXECUTABLE=$PkgConfig"
cmake --build $Build --parallel
Push-Location $Build; ctest --output-on-failure; Pop-Location

# ---- stage: app + Qt runtime + GStreamer runtime subset -------------------
Remove-Item -Recurse -Force $Stage -ErrorAction SilentlyContinue
cmake --install $Build --prefix $Stage
windeployqt --release --qmldir (Join-Path $Root "ui") --no-translations (Join-Path $Stage "virtual-atem-studio.exe")

Copy-Item (Join-Path $Gst "bin\*.dll") $Stage
New-Item -ItemType Directory -Force (Join-Path $Stage "lib\gstreamer-1.0") | Out-Null
$plugins = "coreelements","app","videoconvertscale","videorate","videotestsrc","pango","audioconvert","audioresample",
           "audiotestsrc","audiomixer","volume","level","equalizer","audiofx","matroska","isomp4","flv","mpegtsmux",
           "rtmp2","srt","videoparsersbad","audioparsers","openh264","libav","nvcodec","qsv","mediafoundation","amfcodec",
           "d3d11","wasapi","wasapi2","directsoundsrc","playback","typefindfunctions","autodetect","jpeg","png","videofilter"
foreach ($p in $plugins) {
  $f = Join-Path $Gst "lib\gstreamer-1.0\gst$p.dll"
  if (Test-Path $f) { Copy-Item $f (Join-Path $Stage "lib\gstreamer-1.0") }
}
New-Item -ItemType Directory -Force (Join-Path $Stage "libexec\gstreamer-1.0") | Out-Null
Copy-Item (Join-Path $Gst "libexec\gstreamer-1.0\gst-plugin-scanner.exe") (Join-Path $Stage "libexec\gstreamer-1.0")
Copy-Item (Join-Path $Root "packaging\windows\virtual-atem-studio.ico") $Stage
# Windows virtual camera driver (AkVirtualCamera, GPL-3.0). The app runs it, with the user's
# consent and one UAC prompt, the first time Virtual Camera is switched on.
if ($env:VAS_AKVCAM_INSTALLER -and (Test-Path $env:VAS_AKVCAM_INSTALLER)) {
  New-Item -ItemType Directory -Force (Join-Path $Stage "vcam") | Out-Null
  Copy-Item $env:VAS_AKVCAM_INSTALLER (Join-Path $Stage "vcam\akvirtualcamera-setup.exe")
  Set-Content (Join-Path $Stage "vcam\VERSION.txt") "AkVirtualCamera $env:VAS_AKVCAM_VERSION - https://github.com/webcamoid/akvirtualcamera (GPL-3.0)"
  Write-Host "Bundled AkVirtualCamera $env:VAS_AKVCAM_VERSION"
} else {
  Write-Warning "AkVirtualCamera installer not bundled; users will be asked to install it manually."
}

# ---- code signing (binaries) -------------------------------------------------
function Sign($file) {
  if ($env:VAS_SIGN_PFX) {
    signtool sign /fd SHA256 /tr http://timestamp.digicert.com /td SHA256 /f $env:VAS_SIGN_PFX /p $env:VAS_SIGN_PASSWORD $file
  }
}
Get-ChildItem $Stage -Filter *.exe -Recurse | Where-Object { $_.FullName -notlike "*\vcam\*" } | ForEach-Object { Sign $_.FullName }  # third-party installer keeps its own signature

# ---- MSI + EXE bootstrapper -------------------------------------------------
New-Item -ItemType Directory -Force $Dist | Out-Null
$msi = Join-Path $Dist "VirtualATEMStudio-Setup-x64.msi"
$exe = Join-Path $Dist "VirtualATEMStudio-Setup-x64.exe"
Push-Location (Join-Path $Root "packaging\windows\msi")
wix extension add -g WixToolset.UI.wixext/5.0.2
wix build Package.wxs -ext WixToolset.UI.wixext -arch x64 -d "StageDir=$Stage" -d "Version=$Version" -o $msi
Pop-Location
Sign $msi

$vc = Join-Path $Build "vc_redist.x64.exe"
if (-not (Test-Path $vc)) { Invoke-WebRequest https://aka.ms/vs/17/release/vc_redist.x64.exe -OutFile $vc }
Push-Location (Join-Path $Root "packaging\windows\exe")
wix extension add -g WixToolset.BootstrapperApplications.wixext/5.0.2
wix extension add -g WixToolset.Util.wixext/5.0.2
wix build Bundle.wxs -ext WixToolset.BootstrapperApplications.wixext -ext WixToolset.Util.wixext `
    -d "Version=$Version" -d "MsiPath=$msi" -d "VcRedist=$vc" -o $exe
Pop-Location
Sign $exe

Get-FileHash $msi, $exe -Algorithm SHA256 | ForEach-Object { "$($_.Hash.ToLower())  $(Split-Path -Leaf $_.Path)" } |
  Set-Content (Join-Path $Dist "SHA256SUMS-windows")
Write-Host "Artifacts in $Dist"
