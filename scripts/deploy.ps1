# Copies the Qt libraries and plugins next to a Windows build, so it runs
# outside a Qt environment:
#
#   .\scripts\deploy.ps1                  # bin\msvc-x64\RelWithDebInfo
#   .\scripts\deploy.ps1 -Config Debug    # bin\msvc-x64\Debug
#   .\scripts\deploy.ps1 -DryRun          # only show what would be copied
#
# Needs QTDIR pointing at the Qt install the build used (see BUILDING.md).

param(
  [ValidateSet('msvc-x64')]
  [string]$Preset = 'msvc-x64',
  [ValidateSet('Debug', 'Release', 'RelWithDebInfo', 'MinSizeRel')]
  [string]$Config = 'RelWithDebInfo',
  [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

if (-not $env:QTDIR) {
  throw 'QTDIR is not set. Point it at the Qt install the build used.'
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
)

if ($Config -eq 'Debug') {
  $options += '--debug'
} else {
  $options += '--release'
}

if ($DryRun) {
  $options += '--dry-run'
}

& $windeployqt @options $exe
exit $LASTEXITCODE
