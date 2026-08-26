# PinkRoseLittlePixel2DEngine v6.10 MMX-like Demo

Goal: convert the v6.8 DSL-role integration base into a small Mega-Man-X-like action-platformer demo while keeping each DSL in its correct lane.

## DSL role map

- **RPYL**: boot order and stage launch (`game/main.rpy`).
- **GFO**: object prefabs (`player`, `projectile`, `mmx_drone`, `turret`, `maverick`, `capsule`, `wall`).
- **DDSL2**: player control and live mechanics (`scripts/player_mmx.ddsl2`).
- **FPI**: enemies and boss AI with authentic `:conditions:actions` syntax (`scripts/mmx_*.fpi`).
- **HBX**: player/enemy/projectile/boss hitboxes (`combat/mmx_*.hbx`).
- **BVH**: HUD bars (`hud/mmx_hud.bhud`).
- **GravScript**: platformer gravity profile (`physics/mmx_platformer.grav`).
- **GM Room YY**: stage layout (`rooms/rm_mmx_lab.yy`).
- **Nakama Camera DSL**: side-scroll camera profile (`cameras/mmx_side_scroll.nakama`).
- **LUMI / ScreenLang**: stage select and pause mockups.
- **LuvScript / gkinv**: inventory/armor flags.
- **TLPTL / GateCore**: boss door behavior sample.
- **ATL-N**: intro cutscene stub.
- **Skyhigh**: platformer control-profile metadata.

## Controls

- A/D or Left/Right: move
- Shift: dash
- Space: jump / wall kick
- Hold/release F: buster charge shot
- Q: saber/parry HBX test
- P/I: hitbox/vision debug toggles

## FPI correction

The boss/enemy scripts intentionally use authentic FPI-style lines, e.g.

```fpi
:state=10,plrdistwithin=220:rotatetoplr,timerstart,state=30
:state=30:animate=2,shootplr=10,timerstart,state=31
:state=31,timergreater=42:timerstart,state=10
```

No named `state patrol` blocks are used.
