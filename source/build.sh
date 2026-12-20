#!/bin/sh
set -eu
cd "$(dirname "$0")"
CXX="${CXX:-g++}"
"$CXX" -std=c++17 -Wall -Wextra -Wpedantic -O2 -fstack-protector-strong \
  -Wl,-z,relro,-z,now -s main.cpp -o ../WorkingHours \
  -l:libgtk-3.so.0 -l:libgdk-3.so.0 -l:libgdk_pixbuf-2.0.so.0 \
  -l:libpangocairo-1.0.so.0 -l:libpango-1.0.so.0 -l:libcairo.so.2 \
  -l:libgobject-2.0.so.0 -l:libglib-2.0.so.0 -l:libsqlite3.so.0

