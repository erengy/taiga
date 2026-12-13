# Code style

Conventions for first-party code under `src/` (everything except `src/v1/`) and `tests/`. Formatting, `#include` order and identifier naming are defined in `.clang-format` and `.clang-tidy`, which are the reference for those rules. This document covers how to run the tools and the conventions they don't check.

## Conventions

These aren't checked by any tool:

- Header guard: `#pragma once`.
- File naming: snake_case `.hpp`/`.cpp` pairs.
- Namespaces match the directory (`app`, `base`, `compat`, `gui`, `share`, `sync`, `taiga`, `track`). Exception: `src/media/` uses `anime` (and `anime::list` for list entries), not `media`.
- Classes subclassing `QObject` are Qt-style (`Q_OBJECT`, `Q_DISABLE_COPY_MOVE`).
- Local headers are included with paths relative to `src/` (`"base/log.hpp"`).
- Values of unscoped enums used as plain ints keep a prefix (`ColumnTitle`).
- String keys for XML, JSON and SQL keep the external format's spelling (`"episode_count"`, `:date_start`). Only C++ names follow the naming rules.

## Files and line endings

- **LF** everywhere, enforced by `.gitattributes` (`eol=lf`, independent of `core.autocrlf`) and `.editorconfig`. The only exception is `setup/Taiga.nsi`, which stays CRLF (`-text`).
- `.editorconfig`: UTF-8, final newline, 2-space indent (spaces) for C++.

## Checking changes

`scripts/check.sh` runs clang-format, clang-tidy and clazy on changed C++ files. On Windows, run it from Git Bash; `bash` in PowerShell or cmd may start WSL instead, where the Windows paths in `compile_commands.json` don't work.

```sh
sh scripts/check.sh                  # files changed in git (staged, unstaged, untracked)
sh scripts/check.sh src/foo/bar.cpp  # specific files
```

It updates the copyright range in each changed file's GPLv3 header to end in the current year (and fails if a file has no header; copy it from an existing file), formats every file in place, then runs clang-tidy and clazy in parallel on each changed `.cpp` file and on each changed header's own `.cpp` file (or, for a header without one, one `.cpp` file that includes it), and exits with 1 if a header is missing or clang-tidy or clazy report anything. It uses `build/compile_commands.json`, which every build copies there from its preset's build directory, so build the project first. `src/` is warning-free, and new or changed code should stay that way. The VS Code C/C++ extension also shows clang-tidy findings as you edit.

## clang-tidy

- Fix findings rather than suppressing them. For a deliberate exception, put a targeted `// NOLINTNEXTLINE(check-name)` on the line above the reported line, not a bare `NOLINT`.
- Only disable a check in `.clang-tidy` when it's wrong for the codebase as a whole, and add the reason to the list of disabled checks there.
- Don't run `clang-tidy --fix` across multiple files: it deduplicates header diagnostics, so references in other translation units are missed.

## clazy

clazy (`clazy-standalone`) catches Qt mistakes that clang-tidy can't see (moc types, detaching containers, `QString::arg` chains, ...). It ships with Qt Creator: install `tools_qtcreator_gui` via aqt. The older `tools_qtcreator` package stops at Qt Creator 9, whose LLVM 15 can't parse the MSVC STL.

There is no config file, and VS Code can't run it. `check.sh` runs it through `scripts/clazy.sh`, which holds the project's set of checks (the skipped ones are listed there with reasons) and can also be run on its own. It finds `clazy-standalone` on `PATH` or in the Qt Creator next to the Qt install that `QTDIR` points into, and skips with a warning if neither has it.
