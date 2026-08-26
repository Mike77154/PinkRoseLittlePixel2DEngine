#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
! grep -RIn "malloc\|realloc\|free\|<stdio.h>\|double\|float" include/atln src
