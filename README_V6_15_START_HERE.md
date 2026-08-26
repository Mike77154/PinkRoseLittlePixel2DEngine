# Start here: v6.15 bare runner

This package is a reset point.

## Fast smoke

```sh
./build_headless_gcc.sh
```

## Longer perf test

```sh
./build/PinkRoseLittlePixel2DEngine_headless --headless --root game --frames 6000 --preview build/v615_6000.ppm
```

Outputs:

- `build/perf_report.csv`
- `build/library_integration_order.md`
- `build/PinkRoseLittlePixel2DEngine_preview.ppm`
- `build/v615_6000.ppm`

## Win32 interactive build

On MSYS2/mingw32:

```sh
./build_msys2_mingw32.sh
./build/PinkRoseLittlePixel2DEngine.exe --root game --window
```

Controls:

- Left/Right or A/D: move active actor
- Space: jump / wall jump
- Shift: dash
- F: shoot
- Tab: switch actor
- P: toggle hitbox outlines

## Philosophy

No genre-specific C guards. Physics is opt-in from DSL:

```text
enable gravity 1
enable friction_ground 1
enable wall_slide 1
enable smoothing 0
```
