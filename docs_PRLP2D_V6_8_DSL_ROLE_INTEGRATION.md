# PinkRoseLittlePixel2DEngine v6.8 - DSL Role Integration Pass

This pass locks the architecture as a general 2D action/game runner, not a visual novel generator.
Ren'Py-like tools are support languages inside the engine: boot flow, screens, cutscenes, animation helpers and presentation.

## Core rule

Each DSL exists to make one gameplay/presentation domain comfortable for the scripter.
No DSL should be a vague "general extra" without a territory.

## DSL territories

| DSL / Lib | Territory in PinkRoseLittlePixel2DEngine | Runtime status in this drop |
|---|---|---|
| RPYL | Boot/orchestration, labels, ordered startup, quick prototype flow | Active core |
| GFO | Objects, lifecycle, create/step/render style authoring | Active core |
| DDSL2 | Gameplay rules, input action logic, frame-to-frame conditions | Active core |
| FPI | Enemy/NPC AI FSM scripts | Active core |
| HBX | Combat boxes: hitbox, hurtbox, parry, push, hitstun | Active core |
| GravScript | Physics profiles: gravity, movement physics presets | Active core |
| BVH / BigVaderHudder | HUD: HP, stamina, ammo, meters and gameplay overlays | Active core |
| screenlang | Screens/pantallas: title, pause, game over, inventory screen | Active through bridge |
| lumi | Menus: buttons, options, cursor/menu navigation | Active through bridge |
| luvscript | Pickupables and inventory-use convenience layer | Active through bridge |
| pbb_item_system | World pickup/item primitives used below luvscript | Active through bridge |
| gkinv | Inventory container/storage used below luvscript | Active through bridge |
| PBB2D | Projectiles/bullets/bolts | Active through bridge |
| GV2D | Vision cones/sensors/debug vision | Active through bridge |
| Nakama Camera DSL | 2D camera creation/configuration | Vendored/compiled, role locked |
| Skyhigh CPL | Contextual control profiles: camera + movement + input + sensors + actuators | Vendored intact, role locked, bridge slot reserved |
| TLPTL | Door/gate scripting language | Vendored intact, role locked, parsed offline until namespaced bridge |
| GateCore | Door/gate logical actuator runtime | Active through bridge in this drop |
| ATL-N | Cutscene/tween/transform animation helpers | Vendored/compiled, role locked |
| NEM | Cutscene/event narrative support | Vendored/compiled, role locked |
| VNglutoNeu | Dialogue/cutscene layer, not engine identity | Vendored/compiled, role locked |
| VNRB | Cutscene/narrative rollback/state support | Vendored/compiled, role locked |
| api_telecom | Engine command dispatch/reflection glue | Active core |

## Important distinction

PinkRoseLittlePixel2DEngine is closer to a low-level C89 GameMaker/Construct-like runner:

```txt
RPYL        -> boot/orchestrator
GFO         -> objects
DDSL2       -> gameplay rules/input
FPI         -> AI
HBX         -> combat boxes
GravScript  -> physics profiles
BVH         -> HUD
screenlang  -> screens
lumi        -> menus
luvscript   -> pickupables/inventory use
Nakama      -> cameras
Skyhigh     -> contextual control profiles
TLPTL       -> door/gate scripts
GateCore    -> door/gate actuator
ATL-N/NEM/VNglutoNeu/VNRB -> cutscene support
```

It can support visual-novel-like presentation, but that is not the engine genre. Those tools are support layers.

## What changed in v6.8 integration

- Added `third_party/tlptl/` as the door/gate scripting language vendor package.
- Added `third_party/gatecore/` as the pure C89 door/gate actuator.
- Linked GateCore into the upgrade bridge.
- Published runtime role flags such as `dsl.skyhigh.role`, `dsl.tlptl.role`, `dsl.gatecore.role`, etc.
- Added a GateCore demo gate named `demo_lab_door` requiring `security_card` and producing pending room `rm_lab`.
- Left TLPTL and Skyhigh unlinked by default because both expose intentionally generic public symbols; they should enter through isolated bridge files or renamed wrappers.

## Door subsystem pipeline

```txt
DDSL2 detects interaction input
  -> GFO resolves nearby door object
  -> TLPTL-authored door script defines behavior
  -> GateCore evaluates item/flag/var requirements
  -> PinkRoseLittlePixel2DEngine host callbacks perform message/sound/animation/room transition
```

## Control profile pipeline

```txt
input_scanner/polls/scanemu
  -> DDSL2 emits intent events such as input.aim, input.sprint
  -> Skyhigh CPL changes control profile
  -> Nakama/GX2D receives camera parameters
  -> GravScript/movement receives speed/drive modifiers
```

## UI pipeline

```txt
BVH        = in-game HUD
screenlang = full screen/pantalla composition
lumi       = menu navigation/widgets inside screens
```

## Cutscene pipeline

```txt
RPYL/NEM/VNglutoNeu/VNRB/ATL-N
  -> narrative/cutscene/transition layer
  -> may call screenlang, lumi, ATL-N transforms, camera profiles, or GateCore transitions
```
