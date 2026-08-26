# PinkRoseLittlePixel2DEngine v6.45 — FONT RUNTIME

Project fonts are now first-class runtime assets: fixed font aliases/styles, TrueType `glyf` atlas rendering, new OTF CFF/CFF2 outline raster, WOFF1/EOT container routes, optional WOFF2+Brotli, wrap/alignment/spacing/outline/shadow and DroVerb styled text displayables. No font binaries are bundled. See `README_V6_45_FONT_RUNTIME.md`.

# PinkRoseLittlePixel2DEngine v6.44 — GoldieAudio89 + Monika Text Stack

v6.44 vendors and wires GoldieAudio89 v0.3.0 True Matryoshka and Monika FontCore as provider-driven runtime services. See `README_V6_44_AUDIO_TEXT_STACK.md`.

# PinkRoseLittlePixel2DEngine v6.43 — Visual Modes + Charged Buster Repair + GraphicsScale89

Adds hot-reloadable `withsprite` / `withoutsprite` inspection modes, repairs exact integer DDSL2 storage so medium/big charged buster objects spawn again, and vendors `GraphicsScale89` for factor/percentage/target visual scaling of images and complete sprite animations. See `README_V6_43_VISUAL_MODES_BUSTER_GRAPHICSCALE.md`.

---

# PinkRoseLittlePixel2DEngine v6.40 — Primitive + DroVerb stack

This revision vendors primitive2d_database89 and adds provider-driven Primitive2DBridge89, figure-only PrimitiveVerbs89, and the macro router DroVerb89 (`show` / `draw`). See README_V6_40_PRIMITIVE_DROVERB.md.

# PinkRoseLittlePixel2DEngine v6.39 HOWLUND WINDOW CUTOVER

The active native-window path now runs `GenWinConfigC89 -> PRLP2DHowlundWindow89 -> Howlund Window Maker 89 -> optional OS backend`. The old `third_party/hwnd_window` package and Rendimental HWND-Core stub are removed. The v6.38 display sextet remains the policy layer for window/video/gameplay separation. See `README_V6_39_HOWLUND_WINDOW_CUTOVER.md`.

---

# PinkRoseLittlePixel2DEngine v6.37 SPRITE MICROBRIDGE

The sprite stack now integrates StaticSprite89, ImageSequencer89, RenList89, TileCell89 and GMSpritestrip89 through a lazy SpriteVerbsMicroBridge89. Any DSL that already speaks SpriteVerbs89 can request these assets without knowing their source authoring model. See `README_V6_37_SPRITE_MICROBRIDGE.md`.

---

# PinkRoseLittlePixel2DEngine v6.35 SPRITE RENDER FIX

The v6.34 Sprite Asset Stack is now connected to the actual engine render path. GFO sprite declarations bind to live entity players, SpriteAsset89 has a real framebuffer render provider, and the imgcc0 adapter supports multiple logical source handles over its fixed shared workspace. See `README_V6_35_SPRITE_RENDER_FIX.md`.

---

# PinkRoseLittlePixel2DEngine v6.33 IMGCC0 STRICT CUTOVER

The image stack now vendors `imgcc0 0.6.0` with the ZRAGF cutover. The active
image build is ISO C89 with caller-owned output/temp/file buffers, no dynamic
allocation, no floating types, no explicit 64-bit integer types, and no system
zlib dependency inside the image subsystem.

The v6.32 providerized `CpCwallslideandjump89` remains intact and the stock MMX
DDSL2 tutorial is unchanged. See `README_V6_33_IMGCC0_STRICT_CUTOVER.md`.

---

# PinkRoseLittlePixel2DEngine v6.31 CPC WALL MODULE

## v6.31 CpCwallslideandjump89

The engine now vendors and links `third_party/CpCwallslideandjump89`, a C89,
Q16.16, no-heap ready-made wallslide + walljump macro-mechanic. It is
intentionally **not** registered or used by the stock MMX DDSL2 tutorial; the
tutorial remains the didactic construction from generic rules. See
`README_V6_31_CPC_WALL_MODULE.md`.

**Current patch note:** this package builds on the validated v6.29 sanitation branch and selectively replaces/adds the Fluidum vendors described in `README_V6_30_FLUIDUM_INTEGRATION.md`. Historical documentation below retains its original version labels.

The previous sanitation details remain in `README_V6_29_SANITIZED_VENDORS.md`.

---

# PinkRoseLittlePixel2DEngine v6.18 DDSL2 WORD LAYER

Adds `src/word_conditions.c` and `src/word_actions.c` as the shared vocabulary layer for DDSL2. Fixes release-run with `no_horizontal_input`, adds `place_meeting/place_free`, `ISOnFloor/ISonWall`, frame/time words, and syncs `gx2_transform2d` transforms per entity.

See `docs_G2_V6_18_DDSL2_WORD_LAYER.md`.

# PinkRoseLittlePixel2DEngine

## V5.8 TimeClocker

Vendored `timeclocker_c89` as a gameplay timers/cooldowns/alarms layer. See `docs_G2_V5_8_TIMECLOCKER.md`.
 V5.7 HUD Layer

This build expands V5.6 with BigVaderHudder + gbar89 HUD/meter integration. No previous library was removed.

# PinkRoseLittlePixel2DEngine Runner C89

Este paquete convierte `PinkRoseLittlePixel2DEnginecooler.c` en un **orquestador C89 modular**: el runner ya compilado carga scripts/rooms/assets desde `game/` sin recompilar el motor.

La distribución objetivo es:

```txt
PinkRoseLittlePixel2DEngine.exe
game/
  main.rpy
  mechanics.ddsl2
  objects/*.gfo
  rooms/*.yy
  scripts/*.fpi
  assets/
  save/
```

No necesita DLLs de terceros. En Win32 usa las DLLs normales del sistema: `user32`, `gdi32`, `kernel32`.

## Cómo compilar

### Linux smoke/headless

```sh
./build_linux_smoke.sh
```

Salida esperada:

```txt
PinkRoseLittlePixel2DEngine headless smoke OK. Preview: build/PinkRoseLittlePixel2DEngine_preview.ppm
```

### Windows 32-bit / MinGW

Instala un toolchain i686/MinGW y ejecuta:

```bat
build_win32_mingw32.bat
```

Salida esperada:

```txt
build\PinkRoseLittlePixel2DEngine.exe
```

## Qué queda conectado

```txt
main.rpy
  -> RPYL ejecuta label start
  -> api-telecom despacha comandos del engine
  -> DDSL2 ejecuta mecánicas tipo GML declarativo
  -> GFO compila objetos/prefabs y lifecycle blocks
  -> room .yy instancia objetos al estilo GameMaker room
  -> FPI ejecuta IA clásica FPS Creator/FPSC
  -> ECS89 guarda componentes
  -> world2d mueve/resuelve AABB/collisions
  -> hadron_falcon_collision valida contactos AABB auxiliares
  -> input_scanner + input_hook + polls + scanemu alimentan input lógico
  -> condor_evact conecta eventos a acciones
  -> flags guarda estado persistente
  -> rt_time fija timestep
  -> gxlib2d cámara + transforms + scale/rotate/origin
  -> imgcc0/TGA header + lector TGA fixed-buffer carga sprites externos
  -> anim2d_fixed prepara atlas builtin + animación debug
  -> visual_stack2d genera framebuffer software + sprites
  -> HostAile + presentators/GDI presentan en Win32
```


## Upgrade industrial incluido

Este zip ya trae la capa nueva:

```txt
- Transform component GameMaker-like: x/y, hspeed/vspeed, direction, image_angle, image_xscale, image_yscale, origin, depth
- Sprite component ECS con image_index/image_speed/image_alpha/blend/flip
- Loader TGA externo: header/contrato imgcc0 + ruta fija interna para TGA 24/32-bit sin compresión
- Atlas builtin de fallback generado con anim2d_fixed
- Render de sprites en visual_stack2d con fallback de quad transformado
- CLI headless: --root, --main, --frames, --preview, --no-save, --help
```

Lee `docs_INDUSTRIAL_UPGRADE.md` para el mapa completo.

## Script styles soportados

### `game/main.rpy`

```renpy
label start:
    scene color 10 12 20
    say "PinkRoseLittlePixel2DEngine"
    object "objects/player.gfo"
    object "objects/zombie.gfo"
    mechanics "mechanics.ddsl2"
    room "rooms/rm_demo.yy"
    ai "zombie_0" "scripts/zombie.fpi"
```

### FPS Creator/FPI

```txt
:state=0,plrdistwithin=190:rotatetoplr,movefore=1,state=1
:state=1,plrdistwithin=32:hurtplayer=1
:state=1,plrdistfurther=240:state=0
```

### DDSL2 como capa tipo GML

```txt
ready = 1
clear = "10 12 20"
solid = "wall_top 0 0 640 16"
if ready = 1 then say = "DDSL2 mechanics loaded"
```

### GFO objects

```txt
[zombie]
life = 60
*create
init_actor()
set_color(120, 220, 90)
set_size(24, 24)
set_speed(1)
bind_body()
*step
ai_tick()
*render
draw_self()
```

### GameMaker room `.yy`

`rooms/*.yy` se cargan como metadata/room layout; cada instance con `objectId.name` se convierte en un spawn GFO.

## Archivos importantes

```txt
src/prlp2d_runner.c        Orquestador principal C89
build_win32_mingw32.bat         Build Win32 32-bit estático
build_linux_smoke.sh            Smoke test headless
sources_common.txt              Fuentes runtime comunes
includes_common.txt             Includes/defines comunes
game/main.rpy                   Bootstrap estilo Ren'Py
game/mechanics.ddsl2            Mecánicas
game/objects/*.gfo              Objetos/prefabs
game/scripts/*.fpi              IA FPSC
game/rooms/*.yy                 Rooms GameMaker-like
src/PinkRoseLittlePixel2DEnginecooler_reference.c Tu script original como referencia viva
```

## Nota honesta

El smoke test headless está verificado aquí. No pude ejecutar el `.bat` Win32 dentro de este entorno porque no tengo toolchain MinGW i686 instalado aquí; el script queda preparado para tu PC Windows.


## Patch note: universal Howlund window backend

Rendimental now registers `REN_WIN_BACKEND_HOWM89`. Its adapter is OS-agnostic and fixed-capacity; the host chooses a HOWM89 backend (Win32, X11, Cocoa, or a custom provider). PinkRoseLittlePixel2DEngine's Win32 runner uses the bundled HOWM89 Win32 backend for native window creation while GDI remains only the framebuffer presentation path.


## Patch 2: player movement scripted in GFO/DDSL2

The player no longer uses the hardcoded C `prlp2d_player_input_controller()` path. The runner updates input variables in the DDSL2 store every frame:

```txt
key-left, key-right, key-up, key-down, key-action, key-cancel, key-debug
```

`game/objects/player.gfo` now owns movement from its `*step` lifecycle block:

```ini
*step
script: ddsl2
if key-left = 1 then move-x = -2
if key-right = 1 then move-x = 2
if key-up = 1 then move-y = -2
if key-down = 1 then move-y = 2
:
```

The emitted `move-x = dx` / `move-y = dy` actions is applied to the current GFO instance/self, then world2d collision resolves velocity.


## Patch 3: playable script controller

This patch fixes GameMaker `.yy` fixed-point room coordinates and moves the player controller into `game/objects/player.gfo` as a DDSL2 step block.

Example:

```ddsl
if key.down.left = 1 then move = "x-3 y0"
if key.press.action = 1 then say = "player action pressed from DDSL2/GFO"
```

`key.press.*` is edge-triggered; `key.down.*` is held. Use `key.down.*` for movement.

The executable now tries to locate `game/main.rpy` from `game` and `../game`, so running it from the project root or from `build/` both work.

## Patch 4: GameMaker-like input and optional rooms

DDSL2 now receives GameMaker-like key variables each fixed step:

- `key.hold.NAME` / `key.down.NAME`: held every step.
- `key.pressed.NAME` / `key.press.NAME`: one step on up->down.
- `key.released.NAME` / `key.release.NAME`: one step on down->up.
- `key.frames.NAME`: held-frame counter.

Supported names: `left`, `right`, `up`, `down`, `action`, `cancel`, `debug`.

GFO can now execute an external DDSL2 script from a lifecycle block:

```ini
[player]
*step
load_script("scripts/player_control.ddsl2")
```

Aliases: `load_script`, `script_file`, `execute_script`, `exec`.

Rooms are optional. `game/main.rpy` uses `room "rooms/rm_demo.yy"`; `game/main_no_room.rpy` shows pure RPY prototyping with `spawn` commands.

## Industrial upgrade notes

See `docs_INDUSTRIAL_UPGRADE.md` for the transform/sprite/TGA/Win32 build upgrade notes.
## Industrial upgrade snapshot

This build has a stronger GameMaker-like 2D path:

- ECS sprite component and fixed-buffer sprite asset table.
- `gxlib2d` transform/camera projection for position, scale, origin, angle, and depth.
- `visual_stack2d` texture upload/draw path for sprite rendering.
- `imgcc0` TGA decoding for external sample sprites in `game/assets/sprites/`.
- `anim2d_fixed` builtin/fallback sprite atlas.
- `DDSL2`/`GFO` fields for `sprite`, `image_speed`, `image_angle`, `image_xscale`, `image_yscale`, `origin`, `depth`, `camera_follow`, and `camera_zoom`.
- Refreshed Win32 build script: `build_win32_mingw32.bat`.

See `docs_INDUSTRIAL_UPGRADE.md` for the technical map.


## Industrial Upgrade

Ver `docs_G2_INDUSTRIAL_UPGRADE.md` para la pasada de integración: gxlib2d transforms, sprites visual_stack2d, TGA/imgcc0 path, animación `image_speed`, CLI robusto y mantenimiento del build Win32.


## V5 auto-codec assets

PinkRoseLittlePixel2DEngine V5 integrates `imgcc0` directly into the runner. Use `sprite_auto = "name path frame_w frame_h"` from DDSL2 to load PNG, GIF, BMP, TGA, QOI, PCX, JPEG, WEBP, DDS, TIFF, and PSD sources through the same path. Compressed image paths use the vendored `zragflib` shim; no codec DLLs are required. See `docs_G2_V5_CODECS.md`.

## V5.3 note
This package includes the V5.3 motion layer: `giffy_phys2d` is vendored as an optional body-motion/acceleration layer, and `gravscript` is vendored as a physics-profile DSL. See `docs_G2_V5_3_PHYS2D_GRAVSCRIPT.md`.


## v6.11 ZERO + PICKUPABLES GPT patch

- Tab switches active character between X (`player`) and Zero (`zero`).
- Zero has a DDSL2 saber/parry/wall-kick controller and HBX profile.
- The lab stage now contains health, big health, weapon-energy, heart-tank and subtank pickupables.
- Pickupables are GFO objects resolved by engine-side collision against the active character.
- Smoke build validated with `./build_headless_gcc.sh`.

## v6.17 DDSL2 rule replug

DDSL2 now drives actor behavior through classic `if ... then ...` rules. The runner only exposes generic verbs and key/alias conditions. See `docs_G2_V6_17_DDSL2_RULES_REPLUG.md`.

## v6.19 LIB API WIRING

This build wires the official core DSL runtimes back into the generic runner:

- RPYL boots `game/main.rpy` through `rpyl_load_file()` / `rpyl_run()`.
- DDSL2 rules are translated from ergonomic script form into official DDSL2 AST and run by `ddsl_runtime_run()`.
- FPI AI loads through `fpi_load_script()` and ticks through `fpi_tick_ex()`.
- GKIN/GK89 handles `place_meeting`, `place_free`, `ISOnFloor`, `ISonWall` style condition words.
- GX2D transform is the authoritative transform layer for action writes and movement.

Run benchmark:

```bat
PinkRoseLittlePixel2DEngine.exe --root game --bench --frames 6000
```

Linux smoke result for this package:

```text
PinkRoseLittlePixel2DEngine v6.19 LIB API wiring headless/profiler OK
frames=6000 seconds=1.540000 fps=3896.10 ms_frame=0.2567 rss_kb=14504
official: rpyl=1 ddsl2=1 fpi=1 gkin_fallback=0
```

## v6.20 note - DDSL2 generic KEYORALIAS

DDSL2 input words no longer explode aliases into per-key variables. Authored rules like `if key_hold walkleft then accel_x -1` compile per-rule to official DDSL2 using `key_hold_keyoralias`, with the alias resolved by the input stack immediately before that rule runs.

## v6.22 note - Walljump gated by script-authored wallslide

Walljump no longer triggers just because the actor is touching any wall. The DDSL2 script now derives `ISWallSliding` first:

```text
if ISonLeftWall and ISOffFloor and key_hold walkleft then mark_wallslide
if ISonRightWall and ISOffFloor and key_hold walkright then mark_wallslide
if ISWallSliding and vy > 1.60 then set_vy 1.60
if key_press jump and ISWallSliding then wall_jump
```

So the walljump contract is:

```text
must be off-floor
must be touching the correct side wall
must be pressing into that wall
must be in the script-derived wallslide state
```


## v6.24 note - Wallslide facing authored in DDSL2

Wallslide remains authored in `game/scripts/actor_motion.ddsl2`; the optional builtin wallslide/walljump module is not used for this behavior.

While `ISWallSliding` is active:

```text
if ISWallSliding and ISonLeftWall then face 1
if ISWallSliding and ISonRightWall then face -1
```

This makes the actor face away from the wall during wallslide, matching Mega Man X style: left wall faces right, right wall faces left.

## v6.25 - Charged Buster Authoring

Adds a DDSL2-authored 3-level buster: normal lemon, medium green charged shot, and large light-blue charged shot. No wallslide/walljump builtin is used for this change.


## v6.26 - Buster Release Fix

- Release shot is now authoritative: releasing `shoot` always emits one buster projectile according to charge tier.
- `release_buster_small`, `release_buster_medium`, and `release_buster_big` bypass the normal press-shot cooldown so a charged shot cannot be swallowed by an earlier lemon.
- Big shot threshold is authored as `buster_charge_frames > 137` to include the 2.3s / 138f target.
- Medium shot uses `> 89` and `< 138`; small release uses `< 90`.
