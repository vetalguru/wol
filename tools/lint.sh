#!/usr/bin/env bash
# Runs every linter over the sources. Any finding is an error.
#
# Usage: tools/lint.sh [build directory with compile_commands.json]
# The directory must be configured with clang and with -DWOL_BUILD_TESTS=ON, so that all files are in it.
set -euo pipefail
cd "$(dirname "$0")/.."
build="${1:-build}"

mapfile -t sources < <(git ls-files '*.cpp')
mapfile -t all < <(git ls-files '*.cpp' '*.h')

echo "clang-format"
clang-format-18 --dry-run -Werror "${all[@]}"

echo "cppcheck"
cppcheck --enable=warning,style,performance,portability --std=c++17 --library=googletest --inline-suppr \
    --suppress=missingIncludeSystem --suppress=useStlAlgorithm -DWOL_VERSION='""' \
    --error-exitcode=1 --quiet -I include "${sources[@]}"

echo "clang-tidy"
printf '%s\n' "${sources[@]}" | xargs -P "$(nproc)" -n 1 clang-tidy-18 --quiet -p "$build"

echo "shellcheck"
git ls-files '*.sh' | xargs shellcheck

echo "yamllint"
yamllint --strict .

echo "ruff"
pipx run ruff==0.17.8 check
pipx run ruff==0.17.8 format --check
