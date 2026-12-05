# AGENTS.md

## Project overview

Taiga is an open-source desktop application for anime tracking. It detects anime videos being watched and synchronizes progress with AniList, Kitsu, and MyAnimeList.

This is the **v2 rewrite** (Qt6/C++23), replacing the legacy codebase in `src/v1/`.

## Repository layout

```
src/
├── app/         application: startup, passes settings to components, imports v1 data
├── base/        low-level utilities
├── compat/      reads legacy v1 on-disk data during migration
├── media/       anime domain model and library
├── settings/    user settings (settings.json)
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
setup/           NSIS installer
```

## Code style

`scripts/check.sh` enforces formatting, naming and the license header (and its year). [docs/code-style.md](docs/code-style.md) has the rest.

- New files start with the GPLv3 header (copy it from an existing file) and use `#pragma once`.
- Fix clang-tidy findings rather than suppressing them. For a deliberate exception use `// NOLINTNEXTLINE(check-name)`. Don't run `clang-tidy --fix` across multiple files.

## Code patterns

- Each folder under `src/` except `app/` (the executable) is a static library defined in its own `CMakeLists.txt`. A library may only include headers from the folders whose libraries it links, so the folders form layers (see `src/CMakeLists.txt` for the order). `gui/` may also use `app/`. `check.sh` enforces this.
- Only `app/` and `gui/` read `settings::get()`. Components with a lifetime take their options through `setOptions()`, which only `app/configure.cpp` calls, at startup and on `settings::Settings::changed` (emitted once per batch of keys). Free functions take parameters instead of reading global state. The one exception is `sync::currentServiceId()`, which is also set only by `app/`. To change a component's behavior elsewhere, change the setting. `check.sh` enforces this.

## Building

See [BUILDING.md](BUILDING.md). With MSVC, each tool call starts a new shell, so chain the environment script with every `cmake` call: `. .\scripts\vcvars.ps1; cmake --build --preset msvc-x64-release`.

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
