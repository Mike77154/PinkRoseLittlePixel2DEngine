# Engine map interno

| Dominio | Librería | Integración en `src/prlp2d_runner.c` |
|---|---|---|
| Bootstrap | RPYL | `label start`, comandos `scene`, `say`, `object`, `mechanics`, `room`, `ai`, `flag` |
| API | api-telecom | Tabla de comandos engine-facing: `clear`, `say`, `spawn`, `entity`, `solid`, `mechanics`, `object`, `room`, `ai`, `flag` |
| Mecánicas | DDSL2 | `ddsl_exec_source` con `emit` hacia api-telecom |
| Objetos | GFO | `gfo_compile`, `gfo_spawn`, lifecycle `create/step/render` |
| IA | FPIL/FPI | Condiciones/acciones FPSC: `state`, `always`, `plrdistwithin`, `plrdistfurther`, `random`, `rotatetoplr`, `movefore`, `hurtplayer` |
| Rooms | gm_room_yy | `gm_room_load_file`, instancia `objectId.name` -> GFO spawn |
| Entidades | ECS89 | Componentes Name/Transform/Render/Sprite/Physics/AI/Identity/GFO/Health |
| Mundo | world2d | Cuerpos AABB, grid, move-and-slide |
| Collision aux | Hadron Falcon | Contacto AABB determinista auxiliar |
| Input | input_scanner, input_hook, polls, scanemu | Eventos lógicos y bindings |
| Eventos | condor_evact | event bus / rules / actions |
| Flags | flags | estado persistente `game/save/flags.dat` |
| Time | rt_time | fixed timestep 60 Hz |
| Visual | visual_stack2d | framebuffer software + texturas/sprites `gr_tex_create`/`gr_draw_sprite_ex` |
| Cámara/Transforms | gxlib2d | cámara 2D + transform/affine/scale/rotate/body para entidades |
| Anim | anim2d_fixed | atlas builtin de fallback + animación debug interna |
| Window/Present | Howlund Window Maker 89 + GDI presentation | HOWM89 owns native window creation/control; GDI only presents the framebuffer |
| Assets extra | imgcc0/TGA | loader externo `asset_tga`/`sprite_tga` fixed-buffer |
| Extra vendorizado | gth | retained for future threading; native windows now use Howlund Window Maker 89 |


## Patch 2 — Scripted player input

The C-side hardcoded player controller was removed from the fixed update path. Player motion is now owned by `game/objects/player.gfo` using a GFO lifecycle block with embedded DDSL2:

```ini
*step
script: ddsl2
if key-left = 1 then move-x = -2
if key-right = 1 then move-x = 2
if key-up = 1 then move-y = -2
if key-down = 1 then move-y = 2
:
```

The runner publishes abstract input variables to DDSL2 every frame (`key-left`, `key-right`, `key-up`, `key-down`, `key-action`, `key-cancel`, `key-debug`). DDSL2 normalizes hyphens internally, so the C dispatcher accepts both `move-x`/`move-y` and `move_x`/`move_y`.

Movement emitted from a GFO DDSL2 block is applied to the current `self` entity, then `world2d` resolves collisions.
