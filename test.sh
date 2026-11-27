#!/usr/bin/env bash
# Build and run one graded problem.
#
#   ./test.sh bits/02_fields
#   ./test.sh problems/bits/02_fields/     (tab-completed path works too)
#   ./test.sh --clean bits/02_fields       (rebuild the problem from scratch)
#
# Any extra arguments are passed to ctest, e.g. ./test.sh bits/02_fields -V

set -euo pipefail

root="$(cd "$(dirname "$0")" && pwd)"
build="$root/build"

clean=0
while [[ $# -gt 0 && "$1" == --* ]]; do
    case "$1" in
        --clean) clean=1 ;;
        *) echo "error: unknown option $1" >&2; exit 2 ;;
    esac
    shift
done

if [[ $# -lt 1 ]]; then
    echo "usage: $0 [--clean] <topic>/<problem> [ctest args...]" >&2
    echo "problems:" >&2
    (cd "$root/problems" && ls -d */*/ | sed 's|/$||; s|^|  |') >&2
    exit 2
fi

# Normalize: drop a leading "problems/" and any trailing slash.
problem="${1#problems/}"
problem="${problem%/}"
shift

if [[ ! -f "$root/problems/$problem/test.cpp" ]]; then
    echo "error: no problem at problems/$problem" >&2
    exit 2
fi

target="${problem/\//_}"   # bits/02_fields -> bits_02_fields

# Configure once (this also fetches GoogleTest the first time).
if [[ ! -f "$build/CMakeCache.txt" ]]; then
    cmake -S "$root" -B "$build"
fi

# --clean removes only this problem's objects and binary. (cmake's
# --clean-first would wipe the whole build tree under Ninja.)
if [[ $clean -eq 1 ]]; then
    rm -rf "$build/CMakeFiles/$target.dir" "$build/$target"
fi

cmake --build "$build" --target "$target"

ctest --test-dir "$build" -R "^${problem}/" --output-on-failure "$@"
