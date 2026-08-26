#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/cpcwallslideandjump89_v632
CFLAGS="-std=c89 -pedantic -Wall -Wextra -Werror"
INC="-Ithird_party/CpCwallslideandjump89/include"
SRC="third_party/CpCwallslideandjump89/src/cpcwallslideandjump89.c"
gcc $CFLAGS $INC $SRC third_party/CpCwallslideandjump89/tests/test_cpcwallslideandjump89.c -o build/cpcwallslideandjump89_v632/test_legacy
./build/cpcwallslideandjump89_v632/test_legacy
gcc $CFLAGS $INC $SRC third_party/CpCwallslideandjump89/tests/test_cpcwallslideandjump89_providers.c -o build/cpcwallslideandjump89_v632/test_providers
./build/cpcwallslideandjump89_v632/test_providers
