# PinkRoseLittlePixel2DEngine v5.2 - Camera Jitter Fix

## Qué corregía

En v5.1 el player ya tenía variables estilo GameMaker (`hspeed`, `vspeed`, `speed`, `direction`, `accel`), pero la cámara podía verse con temblorina porque había dos suavizados encadenados:

1. `visual_x_fp / visual_y_fp` seguían al transform físico.
2. La cámara seguía ese transform visual suavizado.

Eso producía una cámara que iba más lenta que el player. Además, en una pantalla pixel-art/software framebuffer, una cámara subpixel que luego redondea al raster puede provocar jitter.

## Cambios v5.2

- Default `camera_smooth = 1`.
- Default `visual_smooth = 1`.
- Default `camera_pixel_snap = 1`.
- Default `camera_follow_visual = 0`.
- La cámara sigue el transform físico (`x_fp/y_fp`) por defecto, no el visual interpolado.
- La cámara se alinea a pixel entero por defecto antes de proyectar.
- Se preserva el residuo subpixel de `x_fp/y_fp` cuando `world2d` acepta el movimiento entero solicitado; si hay colisión en un eje, sólo ese eje se clampa al entero real de `world2d`.

## Comandos nuevos

```ddsl2
camera_smooth = 1          # 1 = cámara pegada; 2..64 = follow con lag
visual_smooth = 1          # 1 = sprite pegado a física; 2..64 = interpolación visual
camera_pixel_snap = 1      # 1 = cámara estable/pixel-perfect; 0 = subpixel camera
camera_follow_visual = 0   # 0 = seguir física; 1 = seguir visual interpolado
```

## Preset recomendado para Resident Evil / arcade 2D

```ddsl2
camera_follow = "player"
camera_zoom = "1000"
camera_smooth = 1
visual_smooth = 1
camera_pixel_snap = 1
camera_follow_visual = 0
```

## Preset experimental suave

```ddsl2
camera_smooth = 4
visual_smooth = 2
camera_pixel_snap = 1
camera_follow_visual = 0
```

## Nota

Si `camera_smooth` es alto, por diseño la cámara se retrasará detrás del player. Para evitar la sensación de que la cámara va lenta, mantener `camera_smooth = 1` mientras se pule movimiento.
