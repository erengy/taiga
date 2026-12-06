#!/bin/sh
# Formats and checks changed C++ files under src/ (excluding src/v1/):
#
#   sh scripts/check.sh                  # files changed in git (staged, unstaged, untracked)
#   sh scripts/check.sh src/foo/bar.cpp  # specific files
#
# 1. License header: updates the copyright range of changed files to end in the
#    current year, and fails if a file has no header.
# 2. Options: fails if code outside src/app/ calls a component's setOptions() or
#    sync::setCurrentServiceId(), since those come from the settings.
# 3. Layers: fails if a file in a library folder includes a header from a
#    folder whose library isn't linked in that folder's CMakeLists.txt.
# 4. clang-format -i on every file.
# 5. clang-tidy on every .cpp file, plus each changed header's own .cpp file
#    (or, for a header without one, one .cpp file that includes it).
# 6. clazy on the same .cpp files (via clazy.sh, skipped if not installed).
#
# clang-tidy and clazy run on files in parallel. They use
# build/compile_commands.json, which every build copies there from its preset's
# build directory, so build the project first. Exits with 1 if a header is
# missing, options are set outside src/app/, a layer is crossed, or clang-tidy
# or clazy report anything.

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

changed=$(git diff --name-only --diff-filter=d HEAD; git ls-files --others --exclude-standard)
if [ $# -eq 0 ]; then
  files=$changed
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

# Translation units: changed .cpp files, plus one .cpp file per changed header.
# Findings in a header show up in any file that includes it, and whether the
# other includers still compile is the build's job.
#
# Prints the header's own .cpp file or, for a header without one, a .cpp file
# that includes it, directly or through other headers (breadth-first)
source_for_header() {
  queue=$1
  seen='
'
  while [ -n "$queue" ]; do
    header=$(printf '%s\n' "$queue" | head -n 1)
    queue=$(printf '%s\n' "$queue" | tail -n +2)
    [ -z "$header" ] && continue
    case "$seen" in *"
$header
"*) continue ;; esac
    seen="$seen$header
"
    own=${header%.*}.cpp
    if [ -f "$own" ]; then
      echo "$own"
      return
    fi
    includers=$(git grep --untracked -l -F -e "#include \"${header#src/}\"" -- \
                'src/*.cpp' 'src/*.hpp' 'src/*.h' ':!src/v1')
    includer=$(printf '%s\n' "$includers" | grep '\.cpp$' | head -n 1)
    if [ -n "$includer" ]; then
      echo "$includer"
      return
    fi
    queue="$queue
$(printf '%s\n' "$includers" | grep -v '\.cpp$')"
  done
}

sources=$(printf '%s\n' "$files" | grep '\.cpp$')
for header in $(printf '%s\n' "$files" | grep -v '\.cpp$'); do
  sources="$sources
$(source_for_header "$header")"
done
sources=$(printf '%s\n' "$sources" | grep -v '^$' | sort -u)

export MSYS_NO_PATHCONV=1
failed=0

count=$(printf '%s\n' "$files" | wc -l | tr -d ' ')

# The header's copyright line is within its first few lines. Only files with
# changes get the current year; files that are just being checked stay as is.
year=$(date +%Y)
echo "== license headers ($count files)"
for file in $files; do
  if ! head -n 5 "$file" | grep -q 'Copyright (C) 2010-[0-9]\{4\}'; then
    echo "$file: missing GPLv3 header (copy it from an existing file)"
    failed=1
  elif printf '%s\n' "$changed" | grep -qxF "$file" &&
       ! head -n 5 "$file" | grep -q "Copyright (C) 2010-$year"; then
    sed -i.bak "1,5s/\(Copyright (C) 2010-\)[0-9]\{4\}/\1$year/" "$file" && rm -f "$file.bak"
    echo "$file: updated copyright year to $year"
  fi
done

# Only app/ passes settings to components. Components are reached through their
# accessors (e.g. `track::updateSession()->setOptions(`), which tells their
# calls apart from Qt's (e.g. `QFileDialog::setOptions`). Declarations and
# definitions start with the return type.
echo "== options ($count files)"
for file in $files; do
  case "$file" in src/app/*) continue ;; esac
  for line in $(grep -nE '(\(\)->setOptions|setCurrentServiceId)\(' "$file" |
                grep -vE 'void [A-Za-z_:]*(setOptions|setCurrentServiceId)\('); do
    echo "$file:${line%%:*}: only src/app/ sets options; change the setting instead"
    failed=1
  done
done

# Static libraries don't stop a library from using a higher one (everything is
# linked into the executable), so check includes against each library's links.
# gui/ and app/ are the top layer and may include anything.
#
# Prints the folders under src/ whose libraries src/<folder>/ links
linked_folders() {
  for target in $(sed -n '/^target_link_libraries(/,/^)/p' "src/$1/CMakeLists.txt" |
                  grep -o 'taiga-[a-z-]*'); do
    library=$(grep -rl --include=CMakeLists.txt "^add_library($target " src)
    [ -n "$library" ] && basename "$(dirname "$library")"
  done
}

echo "== layers ($count files)"
for file in $files; do
  folder=${file#src/}
  folder=${folder%%/*}
  case "$folder" in app | gui) continue ;; esac
  [ -f "src/$folder/CMakeLists.txt" ] || continue
  allowed=" $folder $(linked_folders "$folder" | tr '\n' ' ')"
  for line in $(grep -nE '^#include "[a-z_]+/' "$file"); do
    included=${line#*\"}
    included=${included%%/*}
    [ -d "src/$included" ] || continue
    case "$allowed" in *" $included "*) continue ;; esac
    echo "$file:${line%%:*}: includes $included/, which src/$folder/CMakeLists.txt doesn't link"
    failed=1
  done
done

echo "== clang-format ($count files)"
clang-format -i $files || failed=1

if [ -n "$sources" ]; then
  count=$(printf '%s\n' "$sources" | wc -l | tr -d ' ')

  # Run clazy alongside clang-tidy, so the slowest file of each doesn't add up,
  # and print its output after clang-tidy's
  clazy_output=$(mktemp)
  trap 'rm -f "$clazy_output"' EXIT
  sh "$root/scripts/clazy.sh" $sources >"$clazy_output" 2>&1 &
  clazy_pid=$!

  echo "== clang-tidy ($count files)"
  # One file per job. Each job prints its file and findings together, so
  # parallel output doesn't interleave.
  printf '%s\n' "$sources" | xargs -d '\n' -n 1 -P "$(nproc)" sh -c '
    output=$(clang-tidy -p build --quiet --warnings-as-errors="*" "$1" 2>&1)
    status=$?
    if [ -n "$output" ]; then printf "%s\n%s\n" "$1" "$output"; else printf "%s\n" "$1"; fi
    exit $status
  ' sh || failed=1

  echo "== clazy ($count files)"
  wait "$clazy_pid" || failed=1
  cat "$clazy_output"
fi

if [ "$failed" -ne 0 ]; then
  echo "Checks failed."
  exit 1
fi
echo "All checks passed."
