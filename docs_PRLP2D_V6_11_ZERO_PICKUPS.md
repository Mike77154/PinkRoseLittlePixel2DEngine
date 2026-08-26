# PinkRoseLittlePixel2DEngine v6.11 ZERO + PICKUPABLES PATCH

This patch extends the v6.10 MMX-like demo with a Zero profile and diegetic pickupables.

## Added

- `objects/zero.gfo` — Zero character profile.
- `scripts/zero_mmx.ddsl2` — Zero DDSL2 controller: dash, wall kick, saber, parry, saber wave.
- `combat/zero_player.hbx` — Zero-specific saber/parry HBX profile.
- `objects/mmx_pickups.gfo` — health, big health, weapon energy, heart tank and subtank pickupable classes.
- `assets/sprites/zero_hero.png` and pickup placeholder sprites.
- Room instances in `rooms/rm_mmx_lab.yy`: Zero plus several pickupables placed across the lab stage.

## Runtime/C89 changes

- Added `active_character` to the runner state.
- `Tab` toggles active player between `player`/X and `zero`.
- Camera target follows the active character.
- Upgrade-pack actor pose now tracks the active character.
- Player/Zero DDSL2 control scripts are skipped when their entity is inactive, preventing cloned simultaneous movement.
- Added engine-side pickup collision pass:
  - `pickup_health` heals active character.
  - `pickup_health_big` heals more.
  - `pickup_weapon` restores `weapon_energy`.
  - `pickup_heart` increases max HP and heals.
  - `pickup_subtank` records subtank pickup flag.

## DSL roles preserved

- RPYL: boot/load order.
- GFO: object definitions and lifecycle.
- DDSL2: X/Zero player control rules.
- FPI: enemies and Maverick-lite boss AI.
- HBX: player/enemy/projectile combat boxes.
- BVH: HUD bars.
- LuvScript/GKInv/PBB Item System: upgrade-pack inventory/pickup bridge remains active.
- Nakama Camera: side-scroll camera profile remains included.
- TLPTL/GateCore: boss door/gate layer remains included.

## Validation

```sh
./build_headless_gcc.sh
```

Result: PASS.
