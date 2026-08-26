#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
make
./atln --check examples/renpy_like.atln
./atln_demo >/dev/null
