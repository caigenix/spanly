#!/bin/bash
# Cppcheck on the code built on Linux: Spanly's own sources, tests and benchmarks, using the compile commands of
# a configured build (default build/linux-tidy, as `cmake --preset linux-tidy` makes it).
# Suppressions, each with its reason: tools/cppcheck-suppressions.txt (and inline ones).
#
# Usage: scripts/cppcheck.sh [build directory]
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
BUILD="${1:-build/linux-tidy}"
# An absolute path: with a relative one, Cppcheck 2.19 loses include paths such as the project root.
PROJECT="$(realpath "$BUILD/compile_commands.json")"
exec "${CPPCHECK:-cppcheck}" --project="$PROJECT" \
    --file-filter='*/src/*' --file-filter='*/tests/*' --file-filter='*/bench/*' \
    --enable=warning,style,performance,portability --std=c++23 --library=gtk --library=posix --library=googletest \
    --inline-suppr --suppressions-list=tools/cppcheck-suppressions.txt \
    --suppress=missingIncludeSystem --suppress=checkersReport \
    --error-exitcode=1 -j "$(nproc)" --quiet --template='{file}:{line}: {severity}: {message} [{id}]'
