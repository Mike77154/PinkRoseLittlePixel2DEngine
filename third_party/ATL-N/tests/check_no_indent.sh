#!/bin/sh
set -eu
./atln --check examples/no_indent_braces.atln >/dev/null
./atln --check examples/no_indent_loose.atln >/dev/null
./atln --check examples/transition_spin.atln >/dev/null
