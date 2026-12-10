# Copies the Qt libraries and plugins next to a Windows build, so it runs
# outside a Qt environment:
#
#   .\scripts\deploy.ps1                         # bin\msvc-x64\RelWithDebInfo
#   .\scripts\deploy.ps1 -Config Debug           # bin\msvc-x64\Debug
#   .\scripts\deploy.ps1 -Preset msvc-arm64      # bin\msvc-arm64\RelWithDebInfo
#   .\scripts\deploy.ps1 -Runtime                # also copy the MSVC runtime (installer)
#   .\scripts\deploy.ps1 -DryRun                 # only show what would be copied
#
# Needs QTDIR pointing at the x64 Qt install the build used, and for ARM64 also
# QTDIR_ARM64 at the ARM64 one (see BUILDING.md).

param(
  [ValidateSet('msvc-x64', 'msvc-arm64')]
  [string]$Preset = 'msvc-x64',
  [ValidateSet('Debug', 'RelWithDebInfo')]
  [string]$Config = 'RelWithDebInfo',
  [switch]$Runtime,
  [switch]$DryRun
)

# windeployqt finds the runtime through VCINSTALLDIR, so loading the MSVC
# environment has to happen before it runs. Development builds already run
# inside it; installer staging often does not.
if ($Runtime) {
  . (Join-Path $PSScriptRoot 'vcvars.ps1') -Arch ($Preset -replace 'msvc-', '')
}

$ErrorActionPreference = 'Stop'

# windeployqt always comes from the x64 install, as the ARM64 install's tools
# don't run on x64 hosts.
if (-not $env:QTDIR) {
  throw 'QTDIR is not set. Point it at the x64 Qt install the build used.'
}
$windeployqt = Join-Path $env:QTDIR 'bin\windeployqt.exe'
if (-not (Test-Path $windeployqt)) {
  throw "windeployqt not found at $windeployqt."
}

$dir = Join-Path (Split-Path $PSScriptRoot -Parent) "bin\$Preset\$Config"
$exe = Join-Path $dir 'Taiga.exe'
if (-not (Test-Path $exe)) {
  throw "$exe not found. Build the $Config configuration of the $Preset preset first."
}

$options = @(
  # Put Qt's plugins in one folder instead of several next to the executable
  '--plugindir', (Join-Path $dir 'plugins')
  # The app only loads its own translations (taiga_*.qm, from resources)
  '--no-translations'
  # A Qt Widgets app needs neither the Direct3D shader compilers nor the
  # software OpenGL renderer
  '--no-system-d3d-compiler'
  '--no-system-dxc-compiler'
  '--no-opengl-sw'
  # windeployqt copies the redistributable installer, which needs admin rights.
  # The runtime DLLs are copied app-local below instead.
  '--no-compiler-runtime'
)

# Point windeployqt at the ARM64 install, whose host-qtpaths.bat reports its
# libraries and plugins
if ($Preset -eq 'msvc-arm64') {
  if (-not $env:QTDIR_ARM64) {
    throw 'QTDIR_ARM64 is not set. Point it at the ARM64 Qt install the build used.'
  }
  $options += '--qtpaths', (Join-Path $env:QTDIR_ARM64 'bin\host-qtpaths.bat')
}

if ($Config -eq 'Debug') {
  $options += '--debug'
} else {
  $options += '--release'
}

if ($DryRun) {
  $options += '--dry-run'
}

& $windeployqt @options $exe

# Installer staging has to run on machines without the Visual Studio runtime
# installed, so put the DLLs next to the executable. App-local runtime files work
# without administrator rights, unlike the redistributable installer that
# windeployqt deploys.
if ($Runtime) {
  if (-not $env:VCToolsRedistDir) {
    throw 'VCToolsRedistDir is not set. Run this from a Visual Studio environment.'
  }

  $arch = if ($Preset -eq 'msvc-arm64') { 'arm64' } else { 'x64' }
  $crtDirs = @(Get-ChildItem -Path (Join-Path $env:VCToolsRedistDir $arch) -Directory -Filter 'Microsoft.VC*.CRT')
  if ($crtDirs.Count -eq 0) {
    throw "No Microsoft.VC*.CRT directory found under $env:VCToolsRedistDir\$arch."
  }

  Get-ChildItem -Path (Join-Path $crtDirs[0].FullName '*') -File | Copy-Item -Destination $dir -Force
  Remove-Item -Path (Join-Path $dir 'vc_redist.*') -Force -ErrorAction SilentlyContinue
}
exit $LASTEXITCODE
