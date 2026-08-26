# PinkRoseLittlePixel2DEngine v6.16 WINDOW DEFAULT HOTFIX

## Why this exists
v6.15 was intentionally rebuilt as a clean headless profiler harness, but the default Windows executable still used headless mode. Running `PinkRoseLittlePixel2DEngine` without flags only printed the benchmark result and exited.

## Changes
- Windows default is now interactive window mode.
- `--headless` remains available.
- `--bench` is an alias for headless profiler mode.
- Win32 timing now uses QueryPerformanceCounter instead of `clock()` for the interactive loop.
- Build script message now shows both window and benchmark commands.

## Commands

```bat
build\PinkRoseLittlePixel2DEngine.exe --root game
```

opens a window.

```bat
build\PinkRoseLittlePixel2DEngine.exe --root game --bench --frames 6000
```

runs the profiler and exits.

## Important
This does not reintroduce genre hardcoding. It only changes launcher mode and timing.
Game behavior remains authored from DSL/scripts.

## Windows build quality-of-life
- `build_win32_mingw32.bat` now compiles the runner with `-O2` instead of `-O0`.
- After linking, it copies `build\PinkRoseLittlePixel2DEngine.exe` to project root as `PinkRoseLittlePixel2DEngine.exe`, so running from the root works.
- Added `run_window.bat` and `run_benchmark.bat`.
