#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../third_party/SpriteVerbsMicroBridge89"
make clean
make test
