# PinkRoseLittlePixel2DEngine v6.25 - Charged Buster Authoring

This build keeps movement/wallslide/walljump authored in DDSL2 and adds a 3-level buster through authoring words.

## Authoring rules

```text
if key_press shoot then shoot_buster_small
if key_hold shoot then buster_charge
if key_release shoot and buster_charge_frames > 138 then shoot_buster_big
if key_release shoot and buster_charge_frames > 90 and buster_charge_frames < 138 then shoot_buster_medium
if key_release shoot then reset_buster_charge
```

At 60 fps:

- `90` frames is about 1.5 seconds: medium green projectile.
- `138` frames is about 2.3 seconds: big light-blue projectile, roughly player-sized.

After a charged release, `reset_buster_charge` returns the actor to normal lemon shots until the charge conditions are met again.

## New generic words

Actions:

```text
buster_charge
reset_buster_charge
shoot_buster_small
shoot_buster_medium
shoot_buster_big
```

Conditions / readable variables:

```text
buster_charge_frames
charge_frames
buster_charge_seconds
charge_seconds
```

## Projectile visuals

- Small: yellow, 8x8.
- Medium: green, 16x16.
- Big: light blue, 24x32.

No special wallslide/walljump builtin is used here; the charged buster is authored through DDSL2 words.
