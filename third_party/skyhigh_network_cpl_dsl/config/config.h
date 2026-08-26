#ifndef CPL_CONFIG_H
#define CPL_CONFIG_H

#define CPL_CONFIG_VERSION "dsl_minimumv2-c89-fixed"
#define CPL_CONFIG_SOURCE_CAPACITY (64u * 1024u)
#define CPL_CONFIG_INDENT_WIDTH 4

const char *config_version(void);
int config_indent_width(void);

#endif
