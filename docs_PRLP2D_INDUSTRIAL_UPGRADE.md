# PinkRoseLittlePixel2DEngine — Notas de upgrade industrial

Esta pasada mantiene el runner simple, pero hace que las libs de prioridad alta/media trabajen en el flujo real del engine.

## Activado / reforzado

```txt
gxlib2d        -> transforms, escala, origen, ángulo, cámara
visual_stack2d -> framebuffer, texturas, draw_sprite_ex
imgcc0/TGA     -> carga de sprites externos .tga
anim2d_fixed   -> atlas builtin + avance image_speed/image_index
api-telecom    -> puente de comandos desde DDSL2/RPYL
flags          -> estado persistente y flags de capacidades
condor_evact   -> ruta input/event/action conservada
hostaile       -> ventana/event loop Win32
presentators   -> presentación GDI Win32
```

## Sintaxis GameMaker-like disponible

Desde GFO:

```gml
sprite("spr_player_ext")
image_speed(8)
image_angle(45)
image_xscale(1000)
image_yscale(1000)
origin(12,12)
depth(0)
```

Desde DDSL2:

```txt
sprite_tga = "spr_player_ext assets/sprites/player_ext.tga 16 16"
camera_follow = "player"
camera_zoom = "1000"
debug_draw = "1"
```

## Assets incluidos

```txt
game/assets/sprites/player_ext.tga
game/assets/sprites/zombie_ext.tga
game/assets/sprites/wall_ext.tga
```

Formato esperado:

```txt
TGA 32-bit sin compresión
máximo por sprite externo: 128x128
memoria: fixed buffers dentro de PRLP2D_App
```

## Verificación

```bash
./build_linux_smoke.sh
./build/PinkRoseLittlePixel2DEngine_headless --help
./build/PinkRoseLittlePixel2DEngine_headless --root game --main main_no_room.rpy --frames 5 --preview build/preview_no_room.ppm --no-save
```

## Win32

El entry point de Windows es:

```bat
build_win32_mingw32.bat
```

Esta máquina no tiene MinGW-w64 instalado, así que aquí se validó Linux/headless; el batch Win32 queda actualizado con los mismos `includes_common.txt`, `sources_common.txt` y `sources_win32_extra.txt`.
