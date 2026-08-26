# Phase layout results

## What changed

- Console backends now have **canonical sources** under status and platform subfolders.
- Old flat filenames remain as **compatibility wrappers**.
- Added `CONSOLE_BACKEND_MATRIX.{md,json}`.
- Added `CONSOLE_BACKEND_SOURCES.mk` in both libs.
- Updated `run_final_backend_suite.sh` so it compiles canonical console sources and separately compiles every wrapper for compatibility.

## Verification performed locally

Commands run:

```sh
sh run_phase3_suite.sh
sh run_final_backend_suite.sh
```

Observed result:

- phase 3 suite passed
- final backend suite passed
- wrapper taxonomy audit passed
- compatibility wrappers compiled to object files
- logs written under `build/tests/logs/`
