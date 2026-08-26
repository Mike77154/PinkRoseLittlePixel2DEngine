# PinkRoseLittlePixel2DEngine v6.12 Playable Hotfix

This patch addresses the first real playtest failure: the build compiled, but the playable loop did not expose the intended Mega Man X-like controls.

## Fixed

- Space jump is now guaranteed by a runtime MMX control guard.
- F buster shot now fires on press/release and creates a visible ECS projectile.
- Projectiles now use both the formal PBB2D projectile core and a visible GFO/HBX projectile.
- `projectile_step.ddsl2` no longer uses unsupported `-=` syntax.
- Q saber/parry, P hitboxes, and I vision debug are hard-bound as playable test controls.
- Projectile offset now respects facing and spawns farther outside the player body.

## Architecture note

DDSL2 remains the scripting/authoring layer. The new control guard is a runtime safety layer so a playtest cannot collapse just because a first-frame cooldown, floor probe, or release-only chain fails.

## Controls

| Key | Action |
|---|---|
| A/D, arrows | Move |
| Space | Jump / wall-kick |
| Shift | Dash |
| F | Buster / Zero wave test |
| Q | Saber / parry hitbox |
| P | Toggle hitboxes |
| I | Toggle vision debug |
| Tab | Switch X / Zero |
