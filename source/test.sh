#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/model" "$tmp/storage"; rmdir "$tmp"' EXIT
compiler="${CXX:-g++}"
"$compiler" -std=c++17 -Wall -Wextra -O2 model_test.cpp -o "$tmp/model"
"$compiler" -std=c++17 -Wall -Wextra -O2 store_test.cpp -o "$tmp/storage" -l:libsqlite3.so.0
TZ=Europe/Warsaw "$tmp/model"
"$tmp/storage"
