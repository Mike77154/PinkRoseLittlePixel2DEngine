# PinkRoseLittlePixel2DEngine V5.8 - TimeClocker Gameplay Timers Layer

This release expands PinkRoseLittlePixel2DEngine V5.7 without removing any library.
`timeclocker_c89` is vendored as a gameplay timer/cooldown/alarm layer.

## Role separation

```txt
rt_time        -> engine timing / fixed update base
TimeClocker    -> gameplay timers, cooldowns, loops, alarms, pulses
DDSL2/GFO/FPI  -> script users of those timers
HUD/BVH/gbar89 -> can display timer/cooldown values
```

`TimeClocker` is updated once per fixed update and does not replace `rt_time`.

## Vendored path

```txt
third_party/timeclocker/
├─ include/timeclocker.h
└─ src/timeclocker.c
```

## DDSL2 commands

```ddsl2
timer_frames = "door_delay 120"
timer_seconds = "door_delay 2"
timer_ticks = "hitstop 6"

loop_frames = "blink 8"
loop_seconds = "spawn 5"

cooldown_frames = "shoot 20"
cooldown_seconds = "dash 1"

frame_delay = "flash 8"
tick_delay = "hitstop 6"

stopwatch_start = "life"

timer_stop = "door_delay"
timer_pause = "door_delay"
timer_resume = "door_delay"
timer_reset = "door_delay"
timer_clear = "door_delay"
```

## DDSL2 conditions / bind variables

For existing timers the runner publishes values each frame:

```txt
timer.exists.<name>
timer.active.<name>
timer.done.<name>
timer.fired.<name>
timer.ready.<name>
cooldown.ready.<name>
timer.elapsed.<name>
timer.remaining.<name>
timer.fire_count.<name>
```

DDSL2 normalizes punctuation, so these forms are equivalent:

```ddsl2
if cooldown_ready.shoot then shoot = 1
if cooldown.ready.shoot then shoot = 1
```

A missing `cooldown_ready.<name>` defaults to true, matching cooldown semantics.

## Example player cooldown

```ddsl2
if key.press busterkey and cooldown_ready.shoot then shoot = 1, cooldown_frames = "shoot 20"
```

## Common every pulses

The runner also publishes a few common pulse variables:

```txt
every.frames.2
every.frames.4
every.frames.8
every.frames.16
every.frames.30
every.frames.60
every.seconds.1
every.seconds.2
every.seconds.5
```

Example:

```ddsl2
if every.frames.8 then image_alpha = 220
```

## HUD binds

The base HUD can read FlagStore/DDSL-synchronized values. Future HUD nodes can bind to:

```txt
timer.<name>.remaining
timer.<name>.elapsed
timer.<name>.done
cooldown.<name>.remaining
```

## Build notes

Linux/headless smoke build verified:

```sh
./build_linux_smoke.sh
```

Expected output includes:

```txt
BVH HUD profile loaded
PinkRoseLittlePixel2DEngine headless smoke OK.
```
