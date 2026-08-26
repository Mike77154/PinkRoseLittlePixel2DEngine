#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build/cpcwallslideandjump89
cc -std=c89 -pedantic -Wall -Wextra -Werror \
  -Ithird_party/CpCwallslideandjump89/include \
  third_party/CpCwallslideandjump89/src/cpcwallslideandjump89.c \
  third_party/CpCwallslideandjump89/tests/test_cpcwallslideandjump89.c \
  -o build/cpcwallslideandjump89/test_cpcwallslideandjump89
./build/cpcwallslideandjump89/test_cpcwallslideandjump89
