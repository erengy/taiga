# AGENTS.md

## Project overview

Taiga is an open-source desktop application for anime tracking. It detects anime videos being watched and synchronizes progress with AniList, Kitsu, and MyAnimeList.

This is the **v2 rewrite** (Qt6/C++23), replacing the legacy codebase in `src/v1/`.

## Repository layout

```
src/
├── app/         application: startup, imports v1 data
├── base/        low-level utilities
├── compat/      reads legacy v1 on-disk data during migration
├── media/       anime domain model and library
├── share/       sharing what's being watched: Discord rich presence, HTTP webhook
├── sync/        AniList/Kitsu/MyAnimeList service integrations
├── taiga/       infrastructure: accounts, network, paths, version
├── track/       media player detection, episode recognition, update logic
├── gui/         Qt Widgets UI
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
setup/           Inno Setup installer
tests/           Qt Test unit tests, in folders mirroring src/
```

## Code style

`scripts/check.sh` enforces formatting, naming and the license header (and its year). [docs/code-style.md](docs/code-style.md) has the rest.

- New files start with the GPLv3 header (copy it from an existing file) and use `#pragma once`.
- Fix clang-tidy findings rather than suppressing them. For a deliberate exception use `// NOLINTNEXTLINE(check-name)`. Don't run `clang-tidy --fix` across multiple files.

## Code patterns

- Each folder under `src/` except `app/` (the executable) is a static library defined in its own `CMakeLists.txt`. A library may only include headers from the folders whose libraries it links, so the folders form layers (see `src/CMakeLists.txt` for the order). `gui/` may also use `app/`. `check.sh` enforces this.
- Settings live in one store, `taiga::settingsStore()` (settings.json), which knows nothing about what they mean. Each folder declares the keys it owns, with typed accessors, in its own `settings.hpp` (e.g. `track::settings::libraryFolders()`). A setting belongs to the lowest folder that uses it, and everything else, the GUI included, goes through that folder's accessors. Code reads settings when it needs them instead of keeping copies; to react to a change, use `taiga::settingsStore()->observe()` (called once per batch of keys).

## Building

See [BUILDING.md](BUILDING.md). With MSVC, each tool call starts a new shell, so chain the environment script with every `cmake` call: `. .\scripts\vcvars.ps1; cmake --build --preset msvc-x64-release`.

## Testing

Tests use Qt Test and are built with the project. Run them with the test preset that matches the build preset (e.g. `ctest --preset gcc-x64-release`). With MSVC, chain the environment script as for building.

- Each test is `<name>_test.cpp` in the folder under `tests/` that mirrors the `src/` folder it tests, registered in `tests/CMakeLists.txt` with the libraries it needs.
- Each test builds to an executable in `build/<preset>/tests/<Config>/`, which takes Qt Test's arguments (e.g. a test function's name to run only that one).
- Tests that read or write data use `test::DataFolder` (`tests/utils/data_folder.hpp`), so they never touch real user data.
- When a test runs into a problem in the code it tests, fix the code instead of working around it in the test.

## Before finishing a change

1. Build it (see [Building](#building)) with no new warnings, and run the tests (see [Testing](#testing)). There's no CI, so this is how changes are verified. Don't run the app yourself, since it works with real user data and accounts.
2. Run `sh scripts/check.sh` (on Windows, from Git Bash, not WSL). Fix all findings (see [Code style](#code-style)). If it changed anything or you fixed findings, build again.

## Git usage

- Commit message format: `Summarize change in sentence case`
- Omit articles ("a", "an", "the") from commit message header, unless they're part of a phrase (e.g. "at the same time").
- Add a commit message body only when the header and diff don't explain why the change was made (e.g. removing something that looks useful).
- Prefer atomic commits.
- Never commit unless explicitly asked. Permission from a previous step doesn't count.
- Never push.
