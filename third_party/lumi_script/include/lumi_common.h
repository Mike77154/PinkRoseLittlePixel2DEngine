#ifndef LUMI_COMMON_H
#define LUMI_COMMON_H

#ifdef __cplusplus
extern "C" {
#endif

/* C89 friendly primitive types. */
typedef unsigned char  lumi_u8;
typedef unsigned short lumi_u16;
typedef unsigned long  lumi_u32;
typedef signed long    lumi_i32;
typedef unsigned int   lumi_bool;

#define LUMI_TRUE  ((lumi_bool)1u)
#define LUMI_FALSE ((lumi_bool)0u)

#define LUMI_UNUSED(x) ((void)(x))

typedef lumi_u16 lumi_id;
#define LUMI_ID_NONE ((lumi_id)0xFFFFu)

typedef struct lumi_slice {
    const char* ptr;
    lumi_u16    len;
} lumi_slice;

enum {
    LUMI_LOG_INFO  = 1,
    LUMI_LOG_WARN  = 2,
    LUMI_LOG_ERROR = 3
};

enum {
    LUMI_OK = 0,
    LUMI_ERR = 1,
    LUMI_ERR_OOM = 2,
    LUMI_ERR_PARSE = 3,
    LUMI_ERR_DUP = 4,
    LUMI_ERR_RANGE = 5,
    LUMI_ERR_NOT_FOUND = 6,
    LUMI_ERR_BAD_ARG = 7
};

typedef void (*lumi_log_fn)(void* user, int level, const char* msg, lumi_u32 len);
typedef int  (*lumi_sleep_fn)(void* user, lumi_u32 ms);
typedef int  (*lumi_read_file_fn)(void* user,
                                  const char* path,
                                  char* out_buf,
                                  lumi_u32 out_cap,
                                  lumi_u32* out_len);
typedef int  (*lumi_emit_fn)(void* user, const char* data, lumi_u32 len);

lumi_u16   lumi_cstr_len(const char* s);
lumi_u32   lumi_cstr_len32(const char* s);
lumi_slice lumi_slice_from_parts(const char* p, lumi_u16 n);
lumi_slice lumi_slice_from_cstr(const char* s);
lumi_bool  lumi_slice_is_empty(lumi_slice s);
lumi_bool  lumi_slice_eq(lumi_slice a, lumi_slice b);
lumi_bool  lumi_slice_eq_cstr(lumi_slice a, const char* b);
lumi_bool  lumi_slice_ieq_cstr(lumi_slice a, const char* b);
lumi_bool  lumi_slice_starts_with_cstr(lumi_slice a, const char* b);

void       lumi_mem_zero(void* p, lumi_u32 n);
void       lumi_mem_copy(void* dst, const void* src, lumi_u32 n);

lumi_u32   lumi_parse_u32_slice(lumi_slice s, int* ok);
lumi_i32   lumi_parse_i32_slice(lumi_slice s, int* ok);
void       lumi_u32_to_cstr(lumi_u32 v, char* out, lumi_u16 out_cap);
void       lumi_i32_to_cstr(lumi_i32 v, char* out, lumi_u16 out_cap);

int        lumi_emit_cstr(lumi_emit_fn emit, void* user, const char* s);
int        lumi_emit_slice(lumi_emit_fn emit, void* user, lumi_slice s);
int        lumi_emit_nl(lumi_emit_fn emit, void* user);
int        lumi_emit_indent(lumi_emit_fn emit, void* user, lumi_u16 depth);

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /* LUMI_COMMON_H */
