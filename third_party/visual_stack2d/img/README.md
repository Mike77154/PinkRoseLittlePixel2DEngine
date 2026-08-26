# img

`img` quedó rearmada como un **core C89** de:

- **visual source abstraction**
- **raster pipeline**
- **entrada agnóstica**
- **salida agnóstica**
- **sin malloc / sin stdio / sin float**
- **fixed-point 24.8** para escalado y coordenadas raster

---

## Qué cambió

Antes la librería era un **manager de decoders**.

Ahora el núcleo está separado en cuatro piezas:

```txt
IMG_Source   -> entrada visual
IMG_Surface  -> buffer raster operable
IMG_Pipeline -> loaders opcionales para fuentes codificadas
IMG_Sink     -> salida agnóstica hacia cualquier backend
```

---

## Qué soporta el core

### Entrada agnóstica

- memoria codificada (`img_source_from_encoded_memory`)
- callback de lectura (`img_source_from_callback`)
- píxeles ya decodificados (`img_source_from_raw_pixels`)
- una `IMG_Surface` existente (`img_source_from_surface`)

### Salida agnóstica

- otra `IMG_Surface` vía `img_blit`, `img_scale_nearest`, `img_convert`
- cualquier backend con callback vía `IMG_Sink` + `img_surface_present`

### Raster ops incluidas

- `img_clear`
- `img_fill_rect`
- `img_blit`
- `img_scale_nearest`
- `img_convert`
- `img_read_pixel`
- `img_write_pixel`

---

## Formatos soportados

```c
IMG_FMT_INDEXED8
IMG_FMT_GRAY8
IMG_FMT_RGB565
IMG_FMT_RGB888
IMG_FMT_BGR888
IMG_FMT_RGBA8888
IMG_FMT_BGRA8888
IMG_FMT_ARGB8888
```

> `INDEXED8` lee paleta RGBA8888 si `surface->palette` está presente.
> Al escribir en `INDEXED8`, el core hace fallback a luminancia.

---

## Flujo recomendado

```txt
source -> pipeline/load opcional -> surface -> raster ops -> sink/backend
```

---

## stb_image: entrada directa sin acoplarla al core

La librería no depende de `stb_image`, pero ya puede recibir su salida así:

```c
int w;
int h;
int comp;
unsigned char *pixels;
IMG_Source src;
IMG_Surface surf;

pixels = stbi_load(path, &w, &h, &comp, 4);
img_source_from_raw_pixels(&src,
                           (unsigned short)w,
                           (unsigned short)h,
                           IMG_FMT_RGBA8888,
                           pixels,
                           (unsigned long)w * 4UL,
                           0,
                           pixels);

img_pipeline_load(0, &surf, 0, 0UL, &src, 0);
```

En ese caso el `pipeline` puede ser `0`, porque la fuente ya viene materializada como píxeles.

---

## SDL2: salida sin casar el core con SDL2

Haz un adapter afuera del core:

```c
static int sdl_present(const IMG_Surface *surface,
                       const IMG_Rect *src_rect,
                       int dst_x,
                       int dst_y,
                       void *user)
{
    SDL_Renderer *renderer;
    SDL_Texture *texture;
    SDL_Rect s;
    SDL_Rect d;

    renderer = (SDL_Renderer *)user;

    /* crear o reciclar textura según tu backend */
    /* subir pixels de surface->pixels */
    /* renderizar src_rect -> (dst_x, dst_y) */

    (void)surface;
    (void)src_rect;
    (void)dst_x;
    (void)dst_y;
    (void)renderer;
    (void)texture;
    (void)s;
    (void)d;

    return IMG_OK;
}
```

Luego:

```c
IMG_Sink sink;
img_sink_init(&sink, sdl_present, renderer);
img_surface_present(&surface, 0, &sink, 0, 0);
```

---

## Loader opcional para PNG/BMP/etc.

Los loaders ya no son obligatorios para todo. Solo hacen falta cuando la fuente viene codificada.

Firma:

```c
typedef int (*IMG_LoadFn)(
    IMG_Surface *out,
    void *pixel_buffer, unsigned long pixel_buffer_size,
    const IMG_Source *src,
    void *user
);
```

Registro:

```c
img_pipeline_register_loader(&pipeline,
                             my_png_loader,
                             "png",
                             IMG_HINT_PNG,
                             IMG_SOURCE_MASK(IMG_SOURCE_ENCODED_MEMORY) |
                             IMG_SOURCE_MASK(IMG_SOURCE_READ_CALLBACK));
```

---

## Notas de diseño

- `img_scale_nearest` usa **fixed-point 24.8**.
- `img_blit` hace copia rápida por fila cuando origen y destino comparten formato.
- `img_convert` materializa una nueva `IMG_Surface` en el buffer que tú entregas.
- No hay asignación dinámica en el core.
- No hay dependencia de ningún frontend específico.

---

## Punto de migración importante

Si antes pensabas la lib como:

```txt
datos -> decoder -> imagen
```

ahora la idea es:

```txt
fuente visual -> surface -> raster ops -> sink/backend
```

Ese es el cambio principal.
