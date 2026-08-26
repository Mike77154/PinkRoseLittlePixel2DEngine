#ifndef SLDSL_PUBLIC_H
#define SLDSL_PUBLIC_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*SlDslPublicEmitFn)(void *user, const char *text);

enum {
    SLDSL_PUBLIC_OK = 0,
    SLDSL_PUBLIC_ERR = -1,
    SLDSL_PUBLIC_ERR_CAPACITY = -2,
    SLDSL_PUBLIC_ERR_PARSE = -3
};

enum {
    SLDSL_PUBLIC_PARSE_INDENTED = 0,
    SLDSL_PUBLIC_PARSE_DECLARATIVE = 1,
    SLDSL_PUBLIC_PARSE_AUTO = 2
};

int sldsl_public_workspace_size(void);
int sldsl_public_compile(void *workspace, int workspace_size, const char *source, int parse_mode, SlDslPublicEmitFn diag_emit, void *diag_user);
int sldsl_public_dump_ast(void *workspace, SlDslPublicEmitFn emit, void *user);
int sldsl_public_dump_bytecode(void *workspace, SlDslPublicEmitFn emit, void *user);

#ifdef __cplusplus
}
#endif

#endif
