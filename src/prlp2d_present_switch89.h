#ifndef PRLP2D_PRESENT_SWITCH89_H
#define PRLP2D_PRESENT_SWITCH89_H

#define PRLP2DP89_MAX_W 640
#define PRLP2DP89_MAX_H 360
#define PRLP2DP89_MAX_PIXELS (PRLP2DP89_MAX_W * PRLP2DP89_MAX_H)

#define PRLP2DP89_BACKEND_MEMORY 0
#define PRLP2DP89_BACKEND_GDI 1
#define PRLP2DP89_BACKEND_DIRECTX 2
#define PRLP2DP89_BACKEND_OPENGL 3

#define PRLP2DP89_FILTER_NEAREST 0
#define PRLP2DP89_FILTER_LINEAR 1

typedef struct PRLP2DPresentRect89 {
    int x;
    int y;
    int w;
    int h;
} PRLP2DPresentRect89;

typedef struct PRLP2DPresent89 {
    unsigned int pixels[PRLP2DP89_MAX_PIXELS];
    int render_w;
    int render_h;
    int output_w;
    int output_h;
    int desired_backend;
    int active_backend;
    int hot_reload;
    unsigned int config_hash;
    unsigned int reload_checks;
    unsigned int switches;
    char config_path[260];
    char desired_name[32];
    char active_name[32];
    void *native_window;
#if defined(_WIN32)
    void *gl_hdc;
    void *gl_ctx;
    unsigned int gl_texture;
    int gl_texture_w;
    int gl_texture_h;
    void *dx9;
    void *dx9_device;
    void *dx9_sysmem;
    void *dx9_gpu;
    int dx9_w;
    int dx9_h;
    int dx9_out_w;
    int dx9_out_h;
#endif
} PRLP2DPresent89;

void prlp2dp89_init(PRLP2DPresent89 *p, const char *config_path);
unsigned int *prlp2dp89_buffer(PRLP2DPresent89 *p);
int prlp2dp89_set_render_size(PRLP2DPresent89 *p, int w, int h);
void prlp2dp89_set_output_size(PRLP2DPresent89 *p, int w, int h);
void prlp2dp89_set_native_window(PRLP2DPresent89 *p, void *native_window);
int prlp2dp89_load_config_text(PRLP2DPresent89 *p, const char *text);
int prlp2dp89_reload_config(PRLP2DPresent89 *p);
int prlp2dp89_poll_hot_reload(PRLP2DPresent89 *p, unsigned int frame);
int prlp2dp89_switch_backend(PRLP2DPresent89 *p, int backend);
int prlp2dp89_present(PRLP2DPresent89 *p, const PRLP2DPresentRect89 *rect, int filter_mode);
void prlp2dp89_shutdown(PRLP2DPresent89 *p);
const char *prlp2dp89_backend_name(int backend);
int prlp2dp89_backend_from_name(const char *name);

#endif
