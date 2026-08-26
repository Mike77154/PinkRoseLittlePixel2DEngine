#!/bin/sh
set -e
make -f build/Makefile
./build/tlptl validate examples/door_v10.tlptl
./build/tlptl run examples/door_v10.tlptl mansion_east use
