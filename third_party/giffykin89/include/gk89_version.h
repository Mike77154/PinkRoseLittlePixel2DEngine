#ifndef GK89_VERSION_H
#define GK89_VERSION_H

#include "gk89_config.h"

#ifdef __cplusplus
extern "C" {
#endif

const char *gk89_version_string(void);
int gk89_version_major(void);
int gk89_version_minor(void);
int gk89_version_patch(void);

#ifdef __cplusplus
}
#endif

#endif
