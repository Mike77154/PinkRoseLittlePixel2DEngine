#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../third_party/GraphicsScale89"
rm -f test_graphicscale89
make test_graphicscale89
./test_graphicscale89
rm -f test_graphicscale89
