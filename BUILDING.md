# Building Taiga

## Requirements

- CMake and Ninja (Visual Studio's C++ workload includes both). The minimum CMake version is in `CMakeLists.txt`.
- A C++23 compiler and standard library:

  | Compiler | Minimum                          | Standard library                     |
  |----------|----------------------------------|--------------------------------------|
  | MSVC     | 19.43 (Visual Studio 2022 17.13) | MSVC STL                             |
  | GCC      | 16                               | libstdc++ 16                         |
  | Clang    | —                                | libstdc++ 16 or libc++ 23 (Clang 23) |

  Older standard libraries lack C++23 features the code uses.
- Qt 6 with the Qt Image Formats module (`qtimageformats`). The minimum version and the required modules are in `cmake/QtSetup.cmake`.

## Getting the source

The third-party libraries in `deps/` are git submodules:

```sh
git clone --recurse-submodules https://github.com/erengy/taiga.git
```

In an existing clone, run `git submodule update --init` instead. Run it again whenever a pull updates `deps/`.

## Building

If Qt isn't installed system-wide, point the `QTDIR` environment variable (or `-DCMAKE_PREFIX_PATH`) at the compiler's folder inside the Qt install, not the Qt root.

Configure with the preset for your compiler (`msvc-x64`, `clang-x64` or `gcc-x64`), then build with a build preset, which adds `-debug` or `-release`. `cmake --list-presets` lists them all.

```sh
cmake --preset gcc-x64  # add -DTAIGA_ENABLE_TESTS=OFF to skip building tests
cmake --build --preset gcc-x64-release
```

The executable goes to `bin/<preset>/<Config>/` (e.g. `bin/gcc-x64/RelWithDebInfo/`).

Run the tests with the test preset that matches the build preset:

```sh
ctest --preset gcc-x64-release
```

## Windows

### Setup

In the Visual Studio Installer, select the Desktop development with C++ workload. It includes the x64 build tools, the Windows SDK, and CMake and Ninja (as C++ CMake tools for Windows). For ARM64 builds, also select the MSVC build tools for ARM64/ARM64EC.

Install Qt for MSVC, with Qt Image Formats. Qt's online installer selects neither by default: only MinGW is selected, and Qt Image Formats is under Additional Libraries. ARM64 builds need both installs, of the same Qt version:

| Target | Qt installer     | [aqtinstall](https://github.com/miurahr/aqtinstall) arch | Variable      | Example                           |
|--------|------------------|------------------------------------------|---------------|-----------------------------------|
| x64    | MSVC 2022 64-bit | `win64_msvc2022_64`                      | `QTDIR`       | `C:\Qt\<version>\msvc2022_64`     |
| ARM64  | MSVC 2022 ARM64  | `win64_msvc2022_arm64_cross_compiled`    | `QTDIR_ARM64` | `C:\Qt\<version>\msvc2022_arm64`  |

```sh
aqt install-qt windows desktop <version> <arch> -m qtimageformats
```

The ARM64 install's tools don't run on x64, so ARM64 builds use the ones from the x64 install. They need both `QTDIR` and `QTDIR_ARM64` set; `-DCMAKE_PREFIX_PATH` doesn't replace them.

### Building

A plain shell doesn't have the MSVC environment (`cl`, `INCLUDE`, `LIB`, ...). Dot-source `scripts/vcvars.ps1` in PowerShell to load it. It lasts for the shell session. If script execution is disabled, run `Set-ExecutionPolicy -Scope Process Bypass` first.

```powershell
. .\scripts\vcvars.ps1
cmake --preset msvc-x64
cmake --build --preset msvc-x64-release
```

`msvc-arm64` cross-compiles for ARM64 on an x64 machine. Load its environment in a new shell, since a shell can't switch between the two:

```powershell
. .\scripts\vcvars.ps1 -Arch arm64
cmake --preset msvc-arm64
cmake --build --preset msvc-arm64-release
```

### Deploying

To run the executable outside a Qt environment, `scripts/deploy.ps1` copies the Qt libraries and plugins next to it, using Qt's `windeployqt`:

```powershell
.\scripts\deploy.ps1                         # bin\msvc-x64\RelWithDebInfo
.\scripts\deploy.ps1 -Config Debug           # bin\msvc-x64\Debug
.\scripts\deploy.ps1 -Preset msvc-arm64      # bin\msvc-arm64\RelWithDebInfo
.\scripts\deploy.ps1 -DryRun                 # only show what would be copied
```

### Packaging the installer

The installer is an Inno Setup script, `setup/Taiga.iss`. Stage the release build
with the compiler runtime included, since the target machine may not have Visual
Studio or the VC++ redistributable, then compile the script:

```powershell
.\scripts\deploy.ps1 -Runtime
iscc setup\Taiga.iss
```

`iscc` is the Inno Setup compiler; add its folder to `PATH` or run `ISCC.exe`
from the Inno Setup installation.

The setup program is written to `bin\Taiga-<version>-<arch>-Setup.exe`. Its
version comes from the version resource of `Taiga.exe`, and the staged files
come from `bin\msvc-x64\RelWithDebInfo` unless `-DStageDir` points elsewhere:

```powershell
iscc /DStageDir=..\bin\msvc-x64\RelWithDebInfo setup\Taiga.iss
```

For ARM64, deploy and build the ARM64 configuration, then pass the architecture:

```powershell
.\scripts\deploy.ps1 -Preset msvc-arm64 -Runtime
iscc /DArch=arm64 setup\Taiga.iss
```

`-DArch=arm64` selects `bin\msvc-arm64\RelWithDebInfo` and restricts the
installer to ARM64 Windows. Inno Setup 6.3 or later is required.

The default build keeps its settings, anime list and watch history in a `data`
folder next to the executable (`TAIGA_PORTABLE`), which is why the installer
installs per user and warns about installing under Program Files.
