# PinkRoseLittlePixel2DEngine — industrial upgrade notes

Este paquete mantiene la filosofía original: **runner C89 simple + scripts/rooms/assets en `game/`**. La diferencia es que ahora el runtime usa más librerías reales del sistema para transforms, sprites, asset loading, animación y flujo GameMaker-like.

## Build status

```txt
Linux/headless smoke:
  ./build_linux_smoke.sh
  OK -> build/PinkRoseLittlePixel2DEngine_preview.ppm

CLI smoke:
  ./build/PinkRoseLittlePixel2DEngine_headless --help
  ./build/PinkRoseLittlePixel2DEngine_headless --frames 3 --preview build/test_preview.ppm --no-save
  OK

Win32 target:
  build_win32_mingw32.bat
  Script actualizado para leer sources_common.txt + sources_win32_extra.txt.
  No se enlazó aquí porque este entorno no tiene MinGW/i686 instalado.
```

## Cambios principales

### 1. `gxlib2d` ya sostiene el transform path

`PRLP2DC_Transform` ahora carga campos GameMaker-like y estado de `gxlib2d`:

```txt
x, y, w, h
vx, vy, hspeed, vspeed, speed, direction
image_angle, image_xscale, image_yscale
origin_x, origin_y, depth
gx2_body, gx2_transform2d, gx2_affine2d, gx2_rotate2d, gx2_scale2d
```

El render proyecta cada entidad así:

```txt
local point
  -> gx2_transform2d_apply_point_pivot()
  -> gx2_camera2d_world_to_screen()
  -> visual_stack2d draw
```

### 2. Sprites como componente ECS

Nuevo componente `PRLP2D_COMP_SPRITE`:

```txt
sprite_id
image_index
frame_start / frame_count / frame_local
image_speed / image_tick
image_alpha
image_blend_r/g/b
flip_x / flip_y
```

Los objetos o scripts pueden tocar:

```txt
sprite / sprite_index
image_index
image_speed
image_angle / angle
image_xscale / xscale
image_yscale / yscale
image_alpha / alpha
origin
depth
visible
```

### 3. `visual_stack2d` dibuja sprites reales

La ruta visual ahora crea texturas con `gr_tex_create()` y dibuja frames con `gr_draw_sprite_ex()` cuando no hay rotación. Para rotación/scale/origin usa fallback de quad transformado, manteniendo el smoke robusto.

### 4. `imgcc0` activo vía TGA

El runner incluye el contrato/header de `imgcc0/codecs/TGA/gafnyf_tga.h`, pero para el smoke industrial usa un lector TGA mínimo, fijo y predecible dentro de `prlp2d_runner.c`. El codec pesado `gafnyf_tga.c` queda vendorizado para una fase posterior, sin entrar al build headless por defecto.

Formato de carga desde DDSL2:

```txt
sprite_tga = "spr_player_ext assets/sprites/player_ext.tga 16 16"
sprite_tga = "spr_zombie_ext assets/sprites/zombie_ext.tga 16 16"
sprite_tga = "spr_wall_ext assets/sprites/wall_ext.tga 16 16"
```

Límites intencionales:

```txt
max external sprites: 4
max external sprite size: 128x128
format accepted: uncompressed truecolor TGA 24/32-bit -> RGBA32
allocation model: fixed arrays inside PRLP2D_App
```

### 5. `anim2d_fixed` visible

`anim2d_fixed` genera un atlas builtin de fallback para:

```txt
player
zombie
wall
__builtin
```

También sigue mostrando el tile animado de debug; si faltan assets externos, el engine no queda visualmente muerto.

### 6. Más GameMaker-like sin hacerse pesado

Soporte nuevo/extendido:

```txt
camera_follow / view_object
camera_zoom / view_zoom
debug_draw
sprite / sprite_index
image_index / image_speed
image_angle / image_xscale / image_yscale / image_alpha
origin / depth / visible
```

Movimiento sigue sencillo:

```txt
move = "x-2 y0"
move = "x2 y0"
move = "x0 y-2"
move = "x0 y2"
```

### 7. Medio stack sigue activo

```txt
api-telecom: command bridge
flags: estado persistente
condor_evact: eventos input/collision/acción
DDSL2: mecánicas y control
GFO: lifecycle tipo objeto
FPI: IA zombie
RPYL: bootstrap/scene layer
gm_room_yy: rooms .yy
world2d + hadron: física/collision
rt_time: fixed timestep
input_scanner + input_hook + polls + scanemu: input lógico
HostAile + presentators/GDI: presentación Win32
```

## Flujo runtime

```txt
main.rpy
  -> object definitions loaded from GFO
  -> mechanics.ddsl2 loads TGA sprites + globals
  -> room .yy spawns instances
  -> GFO create assigns sprite/origin/depth/body
  -> DDSL2 step controls player
  -> FPI step controls zombie
  -> world2d/hadron update physical state
  -> gxlib2d projects transforms through camera
  -> visual_stack2d draws sprites/framebuffer
  -> HostAile/presentators show framebuffer on Win32
```

## Archivos tocados

```txt
src/prlp2d_runner.c
game/mechanics.ddsl2
game/assets/sprites/player_ext.tga
game/assets/sprites/zombie_ext.tga
game/assets/sprites/wall_ext.tga
includes_common.txt
sources_common.txt
sources_win32_extra.txt
build_linux_smoke.sh
build_headless_gcc.sh
build_win32_mingw32.bat
build_win32_mingw.bat
docs_INDUSTRIAL_UPGRADE.md
```

## No forzado todavía

`gth` remains vendored for future async work. The old `hwnd_window` package is no longer present: native window policy is `GenWinConfigC89`, and window creation/control is delegated to Howlund Window Maker 89 through a provider bridge.
