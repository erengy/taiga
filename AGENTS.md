# AGENTS.md

## Project overview

Taiga is an open-source desktop application for anime tracking. It detects anime videos being watched and synchronizes progress with AniList, Kitsu, and MyAnimeList.

This is the **v2 rewrite** (Qt6/C++23), replacing the legacy codebase in `src/v1/`.

## Repository layout

```
src/
├── base/        low-level utilities
├── compat/      reads legacy v1 on-disk data during migration
├── media/       anime domain model and library
├── share/       sharing what's being watched: Discord rich presence, HTTP webhook
├── sync/        AniList/Kitsu/MyAnimeList service integrations
├── taiga/       app-level: application, accounts, settings, network, version
├── track/       media player detection, episode recognition, update logic
├── gui/         Qt Widgets UI (static lib "taiga-gui")
├── resources/   Qt resources: icons, styles, SQL, GraphQL queries, translations
└── v1/          legacy codebase: reference only, don't edit

deps/            third-party git submodules
├── anime-relations/  rules redirecting an episode to another anime/episode
├── anisthesia/       detects media players/browser tabs playing video (now-playing detection)
├── anitomy/          parses anime video filenames into structured metadata
├── nstd/             non-standard C++ utility extensions
├── semaver/          semantic version parsing/comparison
└── utf8proc/         Unicode normalization (title/filename normalization)

docs/            documentation
├── code-style.md     conventions and how to run the checks
└── reference/        AniList, Discord RPC, Kitsu and MyAnimeList API docs

cmake/           CMake modules
scripts/         developer scripts
setup/           NSIS installer
```

## Code style

`scripts/check.sh` enforces formatting, naming and the license header (and its year). [docs/code-style.md](docs/code-style.md) has the rest.

- New files start with the GPLv3 header (copy it from an existing file) and use `#pragma once`.
- Fix clang-tidy findings rather than suppressing them. For a deliberate exception use `// NOLINTNEXTLINE(check-name)`. Don't run `clang-tidy --fix` across multiple files.

## Code patterns

- Singletons: app-wide `QObject`s are reached through an accessor declared in the header and defined in the `.cpp` (a function-local `static` parented to `qApp`, like `taiga::settings()`), not `inline` globals.
- Settings: use `taiga::Settings::Key` constants. Code that writes settings only writes them; components that depend on them react to `taiga::Settings::changed` (emitted once per batch of keys).

## Building

Requires CMake, Ninja, a C++23 compiler and a Qt install, with the `QTDIR` env var (or `CMAKE_PREFIX_PATH`) pointing at it. Use the preset for your compiler (`msvc-x64`, `clang-x64` or `gcc-x64`); build presets add `-debug` or `-release`:

```sh
git submodule update --init  # after cloning, and when a pull updates deps/
cmake --preset clang-x64
cmake --build --preset clang-x64-release
```

The executable goes to `bin/<preset>/<Config>/` (e.g. `bin/clang-x64/RelWithDebInfo/`).

### MSVC

A plain shell doesn't have the MSVC environment (`cl`, `INCLUDE`, `LIB`, ...). In PowerShell, dot-source `scripts/vcvars64.ps1` to load it, then configure and build as usual (if script execution is disabled, run `Set-ExecutionPolicy -Scope Process Bypass` first):

```powershell
. .\scripts\vcvars64.ps1
cmake --preset msvc-x64
cmake --build --preset msvc-x64-release
```

The environment lasts for the shell session. If each command runs in a new shell, as agents' tool calls do, chain it with every `cmake` call: `. .\scripts\vcvars64.ps1; cmake --build --preset msvc-x64-release`.

## Before finishing a change

1. Build it (see [Building](#building)) with no new warnings. There's no test suite or CI, so this is how changes are verified. Don't run the app yourself, since it works with real user data and accounts.
2. Run `sh scripts/check.sh` (on Windows, from Git Bash, not WSL). Fix all findings (see [Code style](#code-style)). If it changed anything or you fixed findings, build again.

## Git usage

- Commit message format: `Summarize change in sentence case`
- Omit articles ("a", "an", "the") from commit message header, unless they're part of a phrase (e.g. "at the same time").
- Add a commit message body only when the header and diff don't explain why the change was made (e.g. removing something that looks useful).
- Prefer atomic commits.
- Never commit unless explicitly asked. Permission from a previous step doesn't count.
- Never push.
