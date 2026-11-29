#!/bin/sh
# Formats and checks changed C++ files under src/ (excluding src/v1/):
#
#   sh scripts/check.sh                  # files changed in git (staged, unstaged, untracked)
#   sh scripts/check.sh src/foo/bar.cpp  # specific files
#
# 1. clang-format -i on every file.
# 2. clang-tidy on every .cpp file, plus the .cpp files that include a changed
#    header.
# 3. clazy on the same .cpp files (via clazy.sh, skipped if not installed).
#
# Uses build/compile_commands.json, which every build copies there from its
# preset's build directory, so build the project first. Exits with 1 if
# clang-tidy or clazy report anything.

set -u

root=$(cd "$(dirname "$0")/.." && pwd)

# Make given paths relative to the repository root, resolving them against the
# caller's directory first
files=
for file in "$@"; do
  if [ ! -f "$file" ]; then
    echo "error: $file not found" >&2
    exit 2
  fi
  abs=$(cd "$(dirname "$file")" && pwd)/$(basename "$file")
  files="$files${abs#"$root"/}
"
done

cd "$root" || exit 2

if [ $# -eq 0 ]; then
  files=$(git diff --name-only --diff-filter=d HEAD; git ls-files --others --exclude-standard)
fi
files=$(printf '%s\n' "$files" | grep -E '^src/.*\.(cpp|hpp|h)$' | grep -v '^src/v1/' | sort -u)

if [ -z "$files" ]; then
  echo "No C++ files to check."
  exit 0
fi

for tool in clang-format clang-tidy; do
  if ! command -v "$tool" >/dev/null; then
    echo "error: $tool not found on PATH." >&2
    exit 2
  fi
done

if [ ! -f build/compile_commands.json ]; then
  echo "error: build/compile_commands.json not found. Build the project first." >&2
  exit 2
fi

# Split lists on newlines only, without globbing
IFS='
'
set -f

# Translation units: changed .cpp files, plus .cpp files including a changed header
sources=$(printf '%s\n' "$files" | grep '\.cpp$')
for header in $(printf '%s\n' "$files" | grep -v '\.cpp$'); do
  # A header's own .cpp file includes it without the path
  own=${header%.*}.cpp
  [ -f "$own" ] && sources="$sources
$own"
  includers=$(git grep --untracked -l -F -e "#include \"${header#src/}\"" -- 'src/*.cpp' ':!src/v1')
  sources="$sources
$includers"
done
sources=$(printf '%s\n' "$sources" | grep -v '^$' | sort -u)

export MSYS_NO_PATHCONV=1
failed=0

echo "== clang-format ($(printf '%s\n' "$files" | wc -l | tr -d ' ') files)"
clang-format -i $files || failed=1

if [ -n "$sources" ]; then
  count=$(printf '%s\n' "$sources" | wc -l | tr -d ' ')

  echo "== clang-tidy ($count files)"
  for source in $sources; do
    echo "$source"
    clang-tidy -p build --quiet --warnings-as-errors='*' "$source" || failed=1
  done

  echo "== clazy ($count files)"
  sh "$root/scripts/clazy.sh" $sources || failed=1
fi

if [ "$failed" -ne 0 ]; then
  echo "Checks failed."
  exit 1
fi
echo "All checks passed."
