#!/bin/sh
set -eu
cd "$(dirname "$0")"
build=$(mktemp -d "${TMPDIR:-/tmp}/parity.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
c++ -std=c++17 -Wall -Wextra -Wpedantic -Werror main.cpp -o "$build/parity"
"$build/parity" "$@"
