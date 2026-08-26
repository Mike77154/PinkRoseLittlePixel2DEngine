#ifndef CPL_POLYSYM_H
#define CPL_POLYSYM_H

typedef enum PolysymKind {
    POLYSYM_EMPTY = 0,
    POLYSYM_NAME = 1,
    POLYSYM_VALUE = 2,
    POLYSYM_ACTION = 3
} PolysymKind;

typedef struct Polysym {
    int symbol;
    PolysymKind kind;
} Polysym;

void polysym_set(Polysym *poly, int symbol, PolysymKind kind);

#endif
