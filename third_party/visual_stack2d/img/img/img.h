/* img.h - Visual source abstraction + raster pipeline core
 * C89, sin malloc, sin stdio, sin float/double
 */

#ifndef IMG_H_INCLUDED
#define IMG_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

#ifndef IMG_MAX_LOADERS
#define IMG_MAX_LOADERS 8
#endif

/* Coordenadas y razones en fixed point 24.8 */
typedef long IMG_Fixed;

#define IMG_FIXED_SHIFT      8
#define IMG_FIXED_ONE        ((IMG_Fixed)(1L << IMG_FIXED_SHIFT))
#define IMG_INT_TO_FIXED(v)  ((IMG_Fixed)((long)(v) << IMG_FIXED_SHIFT))
#define IMG_FIXED_TO_INT(v)  ((int)((v) >> IMG_FIXED_SHIFT))
#define IMG_FIXED_FRAC_MASK  ((IMG_Fixed)(IMG_FIXED_ONE - 1L))

/* Color canónico RGBA: 0xRRGGBBAA */
#define IMG_RGBA(r,g,b,a) \
    ((((unsigned long)(r) & 0xFFUL) << 24) | \
     (((unsigned long)(g) & 0xFFUL) << 16) | \
     (((unsigned long)(b) & 0xFFUL) << 8)  | \
     (((unsigned long)(a) & 0xFFUL)))

#define IMG_RGB(r,g,b) IMG_RGBA((r), (g), (b), 255)

#define IMG_RGBA_R(c) ((unsigned char)(((unsigned long)(c) >> 24) & 0xFFUL))
#define IMG_RGBA_G(c) ((unsigned char)(((unsigned long)(c) >> 16) & 0xFFUL))
#define IMG_RGBA_B(c) ((unsigned char)(((unsigned long)(c) >> 8)  & 0xFFUL))
#define IMG_RGBA_A(c) ((unsigned char)(((unsigned long)(c))       & 0xFFUL))

/* Resultado de operaciones */
typedef enum IMG_Result
{
    IMG_OK = 0,
    IMG_ERR_UNSUPPORTED = -1,
    IMG_ERR_BAD_DATA    = -2,
    IMG_ERR_NO_MEMORY   = -3,
    IMG_ERR_TOO_SMALL   = -4,
    IMG_ERR_INTERNAL    = -5,
    IMG_ERR_INVALID     = -6,
    IMG_ERR_RANGE       = -7
} IMG_Result;

/* Formato de píxel genérico */
typedef enum IMG_PixelFormat
{
    IMG_FMT_UNKNOWN = 0,
    IMG_FMT_INDEXED8,
    IMG_FMT_GRAY8,
    IMG_FMT_RGB565,
    IMG_FMT_RGB888,
    IMG_FMT_BGR888,
    IMG_FMT_RGBA8888,
    IMG_FMT_BGRA8888,
    IMG_FMT_ARGB8888
} IMG_PixelFormat;

/* Hint opcional para loaders de datos codificados */
typedef enum IMG_FormatHint
{
    IMG_HINT_ANY = 0,
    IMG_HINT_PNG,
    IMG_HINT_BMP,
    IMG_HINT_RAW,
    IMG_HINT_USER0,
    IMG_HINT_USER1
} IMG_FormatHint;

/* Tipo de fuente visual */
typedef enum IMG_SourceKind
{
    IMG_SOURCE_NONE = 0,
    IMG_SOURCE_ENCODED_MEMORY,
    IMG_SOURCE_READ_CALLBACK,
    IMG_SOURCE_RAW_PIXELS
} IMG_SourceKind;

#define IMG_SOURCE_MASK(kind) \
    ((unsigned long)(1UL << (unsigned long)(kind)))

/* Modo de composición */
typedef enum IMG_BlendMode
{
    IMG_BLEND_COPY = 0,
    IMG_BLEND_ALPHA
} IMG_BlendMode;

/* Rectángulo entero */
typedef struct IMG_Rect
{
    int x;
    int y;
    unsigned short w;
    unsigned short h;
} IMG_Rect;

/* Superficie raster operable */
typedef struct IMG_Surface
{
    unsigned short width;
    unsigned short height;
    IMG_PixelFormat format;

    void *pixels;
    unsigned long pitch;

    void *palette;   /* Para INDEXED8 se asume tabla RGBA8888 de 256 entradas */
    void *userdata;
    unsigned long flags;
} IMG_Surface;

/* Alias útil para código viejo */
typedef IMG_Surface IMG_Image;

/* Lector aleatorio para fuentes callback */
typedef unsigned long (*IMG_ReadFn)(
    void *dst,
    unsigned long offset,
    unsigned long size,
    void *user
);

/* Descriptor de fuente visual */
typedef struct IMG_Source
{
    IMG_SourceKind kind;
    IMG_FormatHint hint;

    const void *data;
    unsigned long size;

    IMG_ReadFn read;
    void *read_user;

    unsigned short width;
    unsigned short height;
    IMG_PixelFormat format;
    void *pixels;
    unsigned long pitch;
    void *palette;
    void *userdata;
} IMG_Source;

/* Loader opcional. Puede decodificar, adaptar o materializar una fuente. */
typedef int (*IMG_LoadFn)(
    IMG_Surface *out,
    void *pixel_buffer, unsigned long pixel_buffer_size,
    const IMG_Source *src,
    void *user
);

/* Descriptor de loader */
typedef struct IMG_Loader
{
    IMG_LoadFn load;
    const char *name;
    IMG_FormatHint hint;
    unsigned long source_mask;
} IMG_Loader;

/* Pipeline / registry */
typedef struct IMG_Pipeline
{
    IMG_Loader loaders[IMG_MAX_LOADERS];
    int loader_count;
} IMG_Pipeline;

/* Alias útil para código viejo */
typedef IMG_Pipeline IMG_Manager;

/* Sink de salida agnóstica: SDL2, framebuffer propio, etc. */
typedef int (*IMG_PresentFn)(
    const IMG_Surface *surface,
    const IMG_Rect *src_rect,
    int dst_x,
    int dst_y,
    void *user
);

typedef struct IMG_Sink
{
    IMG_PresentFn present;
    void *user;
} IMG_Sink;

/* Helpers de formato/superficie */
unsigned short img_bytes_per_pixel(IMG_PixelFormat format);
unsigned long img_min_pitch(unsigned short width, IMG_PixelFormat format);
unsigned long img_surface_required_size(unsigned short width,
                                        unsigned short height,
                                        IMG_PixelFormat format,
                                        unsigned long pitch);
void img_rect_make(IMG_Rect *rect, int x, int y,
                   unsigned short w, unsigned short h);

void img_surface_reset(IMG_Surface *surface);
int img_surface_wrap(IMG_Surface *out,
                     unsigned short width,
                     unsigned short height,
                     IMG_PixelFormat format,
                     void *pixels,
                     unsigned long pitch,
                     void *palette,
                     void *userdata);
int img_surface_bind(IMG_Surface *out,
                     void *pixel_buffer,
                     unsigned long pixel_buffer_size,
                     unsigned short width,
                     unsigned short height,
                     IMG_PixelFormat format,
                     void *palette,
                     void *userdata);
int img_surface_copy(IMG_Surface *out,
                     void *pixel_buffer,
                     unsigned long pixel_buffer_size,
                     const IMG_Surface *src);

int img_read_pixel(const IMG_Surface *surface,
                   int x,
                   int y,
                   unsigned long *rgba_out);
int img_write_pixel(IMG_Surface *surface,
                    int x,
                    int y,
                    unsigned long rgba,
                    IMG_BlendMode mode);

/* Sources */
void img_source_reset(IMG_Source *src);
int img_source_from_encoded_memory(IMG_Source *src,
                                   const void *data,
                                   unsigned long size,
                                   IMG_FormatHint hint);
int img_source_from_callback(IMG_Source *src,
                             IMG_ReadFn read,
                             unsigned long total_size,
                             IMG_FormatHint hint,
                             void *user);
int img_source_from_raw_pixels(IMG_Source *src,
                               unsigned short width,
                               unsigned short height,
                               IMG_PixelFormat format,
                               void *pixels,
                               unsigned long pitch,
                               void *palette,
                               void *userdata);
int img_source_from_surface(IMG_Source *src,
                            const IMG_Surface *surface);
unsigned long img_source_read(const IMG_Source *src,
                              void *dst,
                              unsigned long offset,
                              unsigned long size);

/* Pipeline / loaders */
void img_pipeline_init(IMG_Pipeline *pipeline);
int img_pipeline_register_loader(IMG_Pipeline *pipeline,
                                 IMG_LoadFn fn,
                                 const char *name,
                                 IMG_FormatHint hint,
                                 unsigned long source_mask);
int img_pipeline_load(IMG_Pipeline *pipeline,
                      IMG_Surface *out,
                      void *pixel_buffer,
                      unsigned long pixel_buffer_size,
                      const IMG_Source *src,
                      void *user);

/* Raster ops */
int img_clear(IMG_Surface *dst, unsigned long rgba);
int img_fill_rect(IMG_Surface *dst,
                  const IMG_Rect *rect,
                  unsigned long rgba);
int img_blit(IMG_Surface *dst,
             int dst_x,
             int dst_y,
             const IMG_Surface *src,
             const IMG_Rect *src_rect,
             IMG_BlendMode mode);
int img_scale_nearest(IMG_Surface *dst,
                      const IMG_Rect *dst_rect,
                      const IMG_Surface *src,
                      const IMG_Rect *src_rect,
                      IMG_BlendMode mode);
int img_convert(IMG_Surface *out,
                void *pixel_buffer,
                unsigned long pixel_buffer_size,
                IMG_PixelFormat dst_format,
                const IMG_Surface *src);

/* Sink / salida agnóstica */
void img_sink_init(IMG_Sink *sink, IMG_PresentFn present, void *user);
int img_surface_present(const IMG_Surface *surface,
                        const IMG_Rect *src_rect,
                        IMG_Sink *sink,
                        int dst_x,
                        int dst_y);

#ifdef __cplusplus
}
#endif

#endif /* IMG_H_INCLUDED */
