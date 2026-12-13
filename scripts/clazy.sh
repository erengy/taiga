#!/bin/sh
# Runs clazy on the given source files with the project's set of checks:
#
#   sh scripts/clazy.sh src/path/to/file.cpp [...]
#
# clazy-standalone is looked up on PATH, then in the Qt Creator that ships with
# the Qt install QTDIR points into (<qt-root>/<version>/<compiler> ->
# <qt-root>/Tools/QtCreator). If it isn't found, the script warns and exits
# successfully, since clazy is optional. Runs on files in parallel and uses
# build/compile_commands.json. Exits with 1 if clazy reports anything.

set -u

if [ $# -eq 0 ]; then
  echo "usage: sh scripts/clazy.sh <file.cpp>..." >&2
  exit 2
fi

clazy=$(command -v clazy-standalone)
if [ -z "$clazy" ] && [ -n "${QTDIR:-}" ]; then
  for candidate in "$QTDIR/../../Tools/QtCreator/bin/clang/bin/clazy-standalone.exe" \
                   "$QTDIR/../../Tools/QtCreator/bin/clang/bin/clazy-standalone"; do
    if [ -f "$candidate" ]; then
      clazy=$candidate
      break
    fi
  done
fi
if [ -z "$clazy" ]; then
  echo "warning: clazy-standalone not found; skipping. Install tools_qtcreator_gui via aqt." >&2
  exit 0
fi

checks=level2
# Wants u""_s for every "..." converted to QString. It's noise, and u""_s is
# already used where it matters.
checks=$checks,no-qstring-allocations
# Wants small trivially-copyable types by value; const& is fine.
checks=$checks,no-function-args-by-value
# Its findings (HeaderView) take a copy on purpose to modify it.
checks=$checks,no-function-args-by-ref
# Singletons and MainWindow have no parent by design.
checks=$checks,no-ctor-missing-parent-argument
# The g_ globals in base/log.cpp are fine.
checks=$checks,no-non-pod-global-static
# Mostly false positives (unshared temporaries). The real copies are small and
# not worth const locals at every loop.
checks=$checks,no-range-loop-detach

root=$(cd "$(dirname "$0")/.." && pwd)
# Git Bash: pass Windows tools C:/... paths instead of /c/...
if command -v cygpath >/dev/null; then
  root=$(cygpath -m "$root")
fi

if [ ! -f "$root/build/compile_commands.json" ]; then
  echo "error: build/compile_commands.json not found. Build the project first." >&2
  exit 2
fi

# Keep Git Bash (MSYS) from rewriting other arguments that look like paths
export MSYS_NO_PATHCONV=1

export CLAZY="$clazy"
export CLAZY_DB="$root/build"
export CLAZY_CHECKS="$checks"
export CLAZY_HEADER_FILTER='.*[/\\](src[/\\](app|base|compat|gui|media|share|sync|taiga|track)|tests[/\\][a-z_]+)[/\\].*'

# One file per job. Each job prints its file and findings together, so parallel
# output doesn't interleave. clazy exits with 0 even when it reports warnings,
# so look for them in its output.
printf '%s\n' "$@" | xargs -d '\n' -n 1 -P "$(nproc)" sh -c '
  output=$("$CLAZY" -p "$CLAZY_DB" "-checks=$CLAZY_CHECKS" "-header-filter=$CLAZY_HEADER_FILTER" \
    -extra-arg=-Wno-unused-command-line-argument "$1" 2>&1)
  status=$?
  if [ -n "$output" ]; then printf "%s\n%s\n" "$1" "$output"; else printf "%s\n" "$1"; fi
  [ $status -eq 0 ] || exit 1
  printf "%s\n" "$output" | grep -Eq ": (warning|error):" && exit 1
  exit 0
' sh || exit 1
