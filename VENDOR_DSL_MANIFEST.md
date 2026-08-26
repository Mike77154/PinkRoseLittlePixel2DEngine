# PinkRoseLittlePixel2DEngine DSL Vendor Manifest

This manifest exists so no vendored DSL is treated as an orphan.

| Name | Folder | Role | Active level |
|---|---|---|---|
| RPYL | `third_party/rpyl` | Boot/orchestrator language | Active core |
| DDSL2 | `third_party/ddsl2` | Gameplay rules/input action logic | Active core |
| GFO | `third_party/gfo` | Object/lifecycle scripting | Active core |
| FPI | `third_party/fpi_core` | Enemy/NPC FSM AI | Active core |
| FPI stdlib | `third_party/fpi_stndlib` | Extended FPI helpers/vars/time | Reserved for FPI expansion |
| HBX | `third_party/hbx` | Combat hitboxes/hurtboxes/parry | Active core |
| GravScript | `third_party/gravscript` | Physics profiles | Active core |
| BVH | `third_party/BigVaderHudder_dsl` | HUD DSL | Active core |
| screenlang | `third_party/screenlang` | Screens/pantallas | Active bridge |
| lumi | `third_party/lumi_script` | Menus | Active bridge |
| luvscript | `third_party/luvscript` | Pickupables and inventory use | Active bridge |
| Nakama Camera DSL | `third_party/nakama_camera_dsl` | 2D camera creation/configuration | Compiled role-locked subsystem |
| Skyhigh CPL | `third_party/skyhigh_network_cpl_dsl` | Contextual control profiles | Vendored intact; bridge slot reserved |
| TLPTL | `third_party/tlptl` | Door/gate scripting language | Vendored intact; GateCore runtime path ready |
| GateCore | `third_party/gatecore` | Door/gate logical actuator | Active bridge |
| ATL-N | `third_party/ATL-N` | Cutscene/tween animation helpers | Compiled role-locked subsystem |
| NEM | `third_party/nem_c89` | Cutscene/event support | Compiled role-locked subsystem |
| VNglutoNeu | `third_party/VNglutoNeu` | Dialogue/cutscene layer | Compiled role-locked subsystem |
| VNRB | `third_party/vnrb` | Cutscene/narrative state rollback | Compiled role-locked subsystem |
| api_telecom | `third_party/api_telecom` | Dispatch/reflection glue | Active core |
| gscreen89 | `third_party/gscreen89` | Runtime screen widgets | Active bridge |
| gmenu89 | `third_party/gmenu89` | Menu runtime | Active bridge |
| gkinv | `third_party/gkinv` | Inventory container/storage | Active bridge |
| pbb_item_system | `third_party/pbb_item_system` | World pickupables/items | Active bridge |
| pbb2d | `third_party/pbb2d` | Projectiles | Active bridge |
| gv2d | `third_party/gv2d` | Vision/sensors | Active bridge |

## Notes

- `TLPTL` is the authoring language for doors.
- `GateCore` is the actuator/runtime for doors.
- `Skyhigh` is not network gameplay here; it is the Control Profile Language for contextual control modes.
- `Nakama` owns camera creation/configuration; `Skyhigh` chooses and mutates profiles that may include camera fields.
- `BVH`, `screenlang`, and `lumi` are intentionally separate: HUD, screens, menus.

## v6.27 addition - Graphs Femmes

- `third_party/graphs_femmes/graph_femme_text_overlay.h`
- `third_party/graphs_femmes/graph_femme_text_overlay.c`

Runtime role: backend-agnostic C89 multi-line text overlay. In v6.27 it is wired into the headless/framebuffer renderer as a debug/status overlay. It is intended to later serve HUD/BVH/LUMI/menu text needs without forcing a specific graphics backend.
