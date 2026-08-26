#ifndef CPL_SPAN_H
#define CPL_SPAN_H

typedef struct CplSpan {
    int line;
    int column;
    int length;
} CplSpan;

void span_init(CplSpan *span, int line, int column, int length);

#endif
