# Loads the MSVC x64 build environment (cl, link, INCLUDE, LIB, ...) into the
# current PowerShell session. Dot-source it, or the variables are lost:
#
#   . .\scripts\vcvars64.ps1
#
# Calling vcvars64.bat directly with `&` doesn't work: the batch file runs in a
# child cmd.exe, and the variables it sets die with that process. Instead, run
# it in cmd, print the resulting environment with `set`, and apply that here.

# Already loaded for x64 (vcvars64.bat sets VSCMD_ARG_TGT_ARCH along with cl,
# INCLUDE, LIB, ...). Visual Studio's Developer PowerShell defaults to x86, so
# VSCMD_VER alone isn't enough.
if ($env:VSCMD_ARG_TGT_ARCH -eq 'x64') {
  return
}

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$installPath = & $vswhere -latest -products * `
    -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 `
    -property installationPath
if (-not $installPath) {
  throw 'No Visual Studio installation with the x64 C++ toolset was found.'
}

$vcvars = "$installPath\VC\Auxiliary\Build\vcvars64.bat"
cmd /c "`"$vcvars`" >nul 2>&1 && set" | ForEach-Object {
  if ($_ -match '^([^=]+)=(.*)$') {
    Set-Item -Path "env:$($matches[1])" -Value $matches[2]
  }
}

if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
  throw "Failed to load the MSVC environment from $vcvars."
}
