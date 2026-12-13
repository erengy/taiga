# Loads the MSVC build environment (cl, link, INCLUDE, LIB, ...) for a target
# architecture into the current PowerShell session. Dot-source it, or the
# variables are lost:
#
#   . .\scripts\vcvars.ps1                # x64
#   . .\scripts\vcvars.ps1 -Arch arm64    # ARM64 (cross-compiles on x64 hosts)
#
# Calling vcvarsall.bat directly with `&` doesn't work: the batch file runs in a
# child cmd.exe, and the variables it sets die with that process. Instead, run
# it in cmd, print the resulting environment with `set`, and apply that here.

param(
  [ValidateSet('x64', 'arm64')]
  [string]$Arch = 'x64'
)

# Already loaded for this target (vcvarsall.bat sets VSCMD_ARG_TGT_ARCH along
# with cl, INCLUDE, LIB, ...). Visual Studio's Developer PowerShell defaults to
# x86, so VSCMD_VER alone isn't enough.
if ($env:VSCMD_ARG_TGT_ARCH -eq $Arch) {
  return
}
# Loading on top of another 64-bit target would leave both toolsets in PATH and
# LIB. Developer PowerShell's x86 environment is the exception, as nothing here
# builds for x86.
if ($env:VSCMD_ARG_TGT_ARCH -and $env:VSCMD_ARG_TGT_ARCH -ne 'x86') {
  throw "The MSVC environment is already loaded for $env:VSCMD_ARG_TGT_ARCH. Open a new shell to load it for $Arch."
}

# The machine-level value is the native architecture, even when PowerShell runs
# under emulation.
$hostArch = switch ([Environment]::GetEnvironmentVariable('PROCESSOR_ARCHITECTURE', 'Machine')) {
  'AMD64' { 'x64' }
  'ARM64' { 'arm64' }
  default { throw "Unsupported host architecture: $_." }
}
$vcvarsArch = if ($hostArch -eq $Arch) { $Arch } else { "${hostArch}_$Arch" }

$component = switch ($Arch) {
  'x64' { 'Microsoft.VisualStudio.Component.VC.Tools.x86.x64' }
  'arm64' { 'Microsoft.VisualStudio.Component.VC.Tools.ARM64' }
}
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$installPath = & $vswhere -latest -products * -requires $component -property installationPath
if (-not $installPath) {
  throw "No Visual Studio installation with the $Arch C++ toolset was found."
}

$vcvars = "$installPath\VC\Auxiliary\Build\vcvarsall.bat"
cmd /c "`"$vcvars`" $vcvarsArch >nul 2>&1 && set" | ForEach-Object {
  if ($_ -match '^([^=]+)=(.*)$') {
    Set-Item -Path "env:$($matches[1])" -Value $matches[2]
  }
}

if ($env:VSCMD_ARG_TGT_ARCH -ne $Arch -or
    -not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
  throw "Failed to load the MSVC $Arch environment from $vcvars."
}
