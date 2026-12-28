#!/bin/sh
# Planets: The Exploration of Space
# Original developer: Robinson Technologies (RTS), author Seth Able Robinson.
# Copyright (C) 1992-2026 Elwynor.
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU Affero General Public License as published by
# the Free Software Foundation, either version 3 of the License, or (at your
# option) any later version.  It is distributed WITHOUT ANY WARRANTY; without
# even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR
# PURPOSE.  See the GNU Affero General Public License (file LICENSE) for more
# details, or <https://www.gnu.org/licenses/>.
# Builds a door IGM.   build.sh <igm.c> [output directory]
# Linux with gcc or clang; a Windows program as well if MinGW-w64 is installed.
set -e
[ -n "$1" ] || { echo "usage: build.sh <igm.c> [output directory]"; exit 1; }
kit=$(dirname "$(readlink -f "$0")")
out=${2:-$(dirname "$1")}
name=$(basename "$1" .c)
mkdir -p "$out"
flags="-std=gnu99 -O2 -Wall -Wextra -Wno-unused-parameter -DTEOSIGM_DOOR -I$kit"
${CC:-cc} $flags -o "$out/$name" "$1" "$kit/igmhost.c" "$kit/teosrul.c"
win=${CC_WIN:-x86_64-w64-mingw32-gcc}
if command -v "$win" > /dev/null; then
  "$win" $flags -static -o "$out/$name.exe" "$1" "$kit/igmhost.c" "$kit/teosrul.c" -lws2_32
fi
