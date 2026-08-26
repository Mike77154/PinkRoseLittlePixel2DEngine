#ifndef GK89_CONFIG_H
#define GK89_CONFIG_H

/*
    GiffyKin89 configuration.
    Override these macros before including gk89.h if you need larger static pools.
    C89, no heap, no malloc/free/realloc, fixed point only.
*/

#ifndef GK89_VERSION_MAJOR
#define GK89_VERSION_MAJOR 0
#endif

#ifndef GK89_VERSION_MINOR
#define GK89_VERSION_MINOR 2
#endif

#ifndef GK89_VERSION_PATCH
#define GK89_VERSION_PATCH 0
#endif

#ifndef GK89_VERSION_STRING
#define GK89_VERSION_STRING "0.2.0"
#endif

#ifndef GK89_MAX_OBJECTS
#define GK89_MAX_OBJECTS 128
#endif

#ifndef GK89_MAX_RESULTS
#define GK89_MAX_RESULTS 64
#endif

#ifndef GK89_MAX_EVENTS
#define GK89_MAX_EVENTS 64
#endif

#ifndef GK89_MAX_BUTTONS
#define GK89_MAX_BUTTONS 64
#endif

#ifndef GK89_MAX_AXES
#define GK89_MAX_AXES 16
#endif

#ifndef GK89_MAX_ACTIONS
#define GK89_MAX_ACTIONS 32
#endif

#ifndef GK89_FIX_SHIFT
#define GK89_FIX_SHIFT 8
#endif

#ifndef GK89_DEFAULT_PUSHOUT_STEPS
#define GK89_DEFAULT_PUSHOUT_STEPS 32
#endif

#ifndef GK89_DEFAULT_CONTACT_DIST_PIXELS
#define GK89_DEFAULT_CONTACT_DIST_PIXELS 1000
#endif

#ifndef GK89_MAX_LINE_STEPS
#define GK89_MAX_LINE_STEPS 256
#endif

#ifndef GK89_MAX_SCAN_STEPS
#define GK89_MAX_SCAN_STEPS 256
#endif

#ifndef GK89_MAX_TILEMAP_CELLS
#define GK89_MAX_TILEMAP_CELLS 1024
#endif

/* One frame as fixed point 1.0 in the default examples. */
#ifndef GK89_DEFAULT_DT_SHIFT
#define GK89_DEFAULT_DT_SHIFT 8
#endif

#endif
