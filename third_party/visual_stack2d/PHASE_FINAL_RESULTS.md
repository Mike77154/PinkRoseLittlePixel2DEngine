# Phase final results

## What changed

- `gr-apix`: canonical console sources moved into `public_native/`, `experimental_public/`, and `gated/` subtrees, with the original flat files preserved as wrappers.
- `rendimental`: canonical console presenter sources moved into matching status/platform subtrees, again with wrapper compatibility files.
- Added source-list helper files and a machine-readable console matrix.
- The libraries remain independent: `img`, `gr-apix`, `grv`, `rendimental`, and `vs2d` are still separate blocks, while `vs2d` continues to act as the glue layer.

## Verification performed locally

Commands run:

```sh
sh build_demo.sh
sh run_phase3_suite.sh
sh run_final_backend_suite.sh
```

Observed result:

- demo generated: `build/demo_vs2d.ppm`
- `gr backend matrix ok`
- `rendimental backend matrix ok`
- wrapper taxonomy audit ok
- flat compatibility wrappers compile cleanly as objects
- previous phase tests still pass
- logs are under `build/tests/logs/`
