# PinkRoseLittlePixel2DEngine v6.26 - Buster Release Fix

This patch keeps the charged buster in DDSL2 authoring while fixing release behavior.

## Authoring

```text
if key_press shoot then shoot_buster_small
if key_hold shoot then buster_charge
if key_release shoot and buster_charge_frames > 137 then release_buster_big
if key_release shoot and buster_charge_frames > 89 and buster_charge_frames < 138 then release_buster_medium
if key_release shoot and buster_charge_frames < 90 then release_buster_small
if key_release shoot then reset_buster_charge
```

## Behavior

- Tap/press can still shoot small lemons.
- Releasing the button always shoots the tier reached at release time.
- Big shot: 138 frames or more, light-blue/turquoise, player-sized.
- Medium shot: 90 to 137 frames, green.
- Small release shot: under 90 frames.
- Release shots bypass normal shoot cooldown so the charged shot is never swallowed by the press-shot cooldown.
