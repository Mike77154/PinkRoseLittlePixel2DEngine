# Changelog

## 0.3.0 - Industrial progress/meter upgrade

- Added range/start-value mode.
- Added symmetrical-origin mode.
- Added label abstraction with percent, value, value/max, task, and custom modes.
- Added optional `draw_text` and `measure_text` callbacks to `GBar89_RenderOps`.
- Added text recording/replay to `GBar89_CommandBuffer`.
- Added indeterminate progress animation phase, speed, and block size.
- Added `GBar89_Task` for completed/total/elapsed/ETA/rate/postfix progress tracking.
- Added refresh throttling helper for task rendering.
- Added ASCII formatting for meters, tasks, and elapsed/ETA time.
- Added layout helpers for outer, inner, fill, and range rectangles.
- Added theme APIs and built-in health/progress/terminal/boss/mono/toxic themes.
- Added task-progress preset.
- Improved percent calculation to avoid large-range multiplication overflow.
- Expanded self-tests for range layout, labels, command-buffer text, indeterminate phase, task ETA/rate, and huge range percentages.

## 0.2.0 - Agnostic upgrade

- Added renderer-agnostic core implementation.
- Added command-buffer recording/replay.
- Added presets for health, progress, stamina, boss, overlay, segmented bars.
- Added validation and sanitizer.
- Added center-out, outside-in, vertical and reverse directions.
- Added overlays, segmented drawing, patterns, markers and layer pips.
- Added compatibility demo and showcase demo.
