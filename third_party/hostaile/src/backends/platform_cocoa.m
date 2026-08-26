/* platform_cocoa.m - macOS Cocoa platform backend (Objective-C)
 *
 * NOTE:
 *  - This is a minimal backend intended to be self-contained (Cocoa only).
 *  - It manually pumps the event loop (no [NSApp run]).
 *
 * To disable: define HOSTAILE_DISABLE_COCOA.
 */

#if defined(__APPLE__) && !defined(HOSTAILE_DISABLE_COCOA)

#import <Cocoa/Cocoa.h>
#include <mach/mach_time.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "hostaile/hostaile_backend.h"

#define HOSTA_COCOA_MAX_WINDOWS 64

typedef struct Cocoa_WindowState {
    NSWindow* window;
    NSView*   view;
    id        delegate;
    int should_close;
} Cocoa_WindowState;

typedef struct Cocoa_PlatformState {
    int quit_requested;

    Cocoa_WindowState* windows[HOSTA_COCOA_MAX_WINDOWS];
    int window_count;

    double tick_to_seconds;
    uint64_t tick_start;
} Cocoa_PlatformState;

@interface HostAileWindowDelegate : NSObject <NSWindowDelegate>
{
    Cocoa_WindowState* _ws;
}
- (id)initWithWindowState:(Cocoa_WindowState*)ws;
@end

@implementation HostAileWindowDelegate
- (id)initWithWindowState:(Cocoa_WindowState*)ws
{
    self = [super init];
    _ws = ws;
    return self;
}
- (void)windowWillClose:(NSNotification*)notification
{
    (void)notification;
    if (_ws) _ws->should_close = 1;
}
@end

static double cocoa_now_seconds(Cocoa_PlatformState* ps)
{
    uint64_t t = mach_absolute_time();
    return (double)(t - ps->tick_start) * ps->tick_to_seconds;
}

static Host_Result cocoa_init(void** out_platform_state)
{
    Cocoa_PlatformState* ps;
    mach_timebase_info_data_t tb;

    if (!out_platform_state) return HOSTA_ERROR_ARGUMENT;

    ps = (Cocoa_PlatformState*)malloc(sizeof(Cocoa_PlatformState));
    if (!ps) return HOSTA_ERROR_OUT_OF_MEM;
    memset(ps, 0, sizeof(Cocoa_PlatformState));

    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        [NSApp finishLaunching];
        [NSApp activateIgnoringOtherApps:YES];
    }

    mach_timebase_info(&tb);
    ps->tick_to_seconds = ((double)tb.numer / (double)tb.denom) / 1000000000.0;
    ps->tick_start = mach_absolute_time();

    *out_platform_state = ps;
    return HOSTA_OK;
}

static void cocoa_shutdown(void* platform_state)
{
    Cocoa_PlatformState* ps = (Cocoa_PlatformState*)platform_state;
    int i;

    if (!ps) return;

    @autoreleasepool {
        for (i = 0; i < ps->window_count; ++i) {
            Cocoa_WindowState* ws = ps->windows[i];
            if (ws && ws->window) {
                [ws->window close];
                ws->window = nil;
            }
            if (ws && ws->delegate) {
                [ws->delegate release];
                ws->delegate = nil;
            }
            if (ws) free(ws);
            ps->windows[i] = 0;
        }
    }

    free(ps);
}

static void cocoa_add_window(Cocoa_PlatformState* ps, Cocoa_WindowState* ws)
{
    if (!ps || !ws) return;
    if (ps->window_count >= HOSTA_COCOA_MAX_WINDOWS) return;
    ps->windows[ps->window_count++] = ws;
}

static void cocoa_remove_window(Cocoa_PlatformState* ps, Cocoa_WindowState* ws)
{
    int i, j;
    if (!ps || !ws) return;
    for (i = 0; i < ps->window_count; ++i) {
        if (ps->windows[i] == ws) {
            for (j = i; j < ps->window_count - 1; ++j) {
                ps->windows[j] = ps->windows[j + 1];
            }
            ps->windows[ps->window_count - 1] = 0;
            ps->window_count -= 1;
            return;
        }
    }
}

static Host_Result cocoa_window_create(void* platform_state,
                                      const Host_WindowDesc* desc,
                                      void** out_window_state)
{
    Cocoa_PlatformState* ps = (Cocoa_PlatformState*)platform_state;
    Cocoa_WindowState* ws;
    int w, h;
    const char* title_c;
    NSString* title;
    NSUInteger style;

    if (!ps || !desc || !out_window_state) return HOSTA_ERROR_ARGUMENT;
    if (ps->window_count >= HOSTA_COCOA_MAX_WINDOWS) return HOSTA_ERROR_OUT_OF_MEM;

    ws = (Cocoa_WindowState*)malloc(sizeof(Cocoa_WindowState));
    if (!ws) return HOSTA_ERROR_OUT_OF_MEM;
    memset(ws, 0, sizeof(Cocoa_WindowState));

    w = (desc->width > 0) ? desc->width : 640;
    h = (desc->height > 0) ? desc->height : 480;

    title_c = desc->title ? desc->title : "HostAile";
    title = [NSString stringWithUTF8String:title_c];

    style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable;
    if (desc->resizable) style |= NSWindowStyleMaskResizable;

    @autoreleasepool {
        NSRect rect = NSMakeRect(100, 100, w, h);
        ws->window = [[NSWindow alloc] initWithContentRect:rect
                                                 styleMask:style
                                                   backing:NSBackingStoreBuffered
                                                     defer:NO];
        [ws->window setTitle:title];
        ws->view = [ws->window contentView];

        ws->delegate = [[HostAileWindowDelegate alloc] initWithWindowState:ws];
        [ws->window setDelegate:ws->delegate];

        if (desc->visible) {
            [ws->window makeKeyAndOrderFront:nil];
        }
        ws->should_close = 0;
    }

    cocoa_add_window(ps, ws);

    *out_window_state = ws;
    return HOSTA_OK;
}

static void cocoa_window_destroy(void* platform_state, void* window_state)
{
    Cocoa_PlatformState* ps = (Cocoa_PlatformState*)platform_state;
    Cocoa_WindowState* ws = (Cocoa_WindowState*)window_state;

    if (!ps || !ws) return;

    cocoa_remove_window(ps, ws);

    @autoreleasepool {
        if (ws->window) {
            [ws->window close];
            [ws->window release];
            ws->window = nil;
        }
        if (ws->delegate) {
            [ws->delegate release];
            ws->delegate = nil;
        }
    }

    free(ws);

    if (ps->window_count <= 0) ps->quit_requested = 1;
}

static Host_Result cocoa_window_set_title(void* platform_state, void* window_state, const char* title)
{
    Cocoa_WindowState* ws = (Cocoa_WindowState*)window_state;
    (void)platform_state;

    if (!ws || !ws->window || !title) return HOSTA_ERROR_ARGUMENT;

    @autoreleasepool {
        NSString* t = [NSString stringWithUTF8String:title];
        [ws->window setTitle:t];
    }
    return HOSTA_OK;
}

static void cocoa_window_get_client_size(void* platform_state, void* window_state, int* out_w, int* out_h)
{
    Cocoa_WindowState* ws = (Cocoa_WindowState*)window_state;
    (void)platform_state;
    if (!ws || !ws->view || !out_w || !out_h) return;

    @autoreleasepool {
        NSRect b = [ws->view bounds];
        *out_w = (int)b.size.width;
        *out_h = (int)b.size.height;
    }
}

static int cocoa_window_should_close(void* platform_state, void* window_state)
{
    (void)platform_state;
    if (!window_state) return 1;
    return ((Cocoa_WindowState*)window_state)->should_close ? 1 : 0;
}

static Host_Result cocoa_window_query(void* platform_state, void* window_state, HostA_U32 iid, Host_NativeHandle* out)
{
    Cocoa_WindowState* ws = (Cocoa_WindowState*)window_state;
    (void)platform_state;

    if (!ws || !out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;

    if (iid == HOSTA_IID_NATIVE_WINDOW) {
        out->ptr = (void*)ws->window;
        out->uptr = (HostA_UPTR)ws->window;
        return HOSTA_OK;
    }

    return HOSTA_ERROR_UNSUPPORTED;
}

static Host_Result cocoa_query(void* platform_state, HostA_U32 iid, Host_NativeHandle* out)
{
    (void)platform_state;
    (void)iid;
    if (!out) return HOSTA_ERROR_ARGUMENT;
    out->ptr = 0;
    out->uptr = 0;
    return HOSTA_ERROR_UNSUPPORTED;
}

static int cocoa_poll_events(void* platform_state)
{
    Cocoa_PlatformState* ps = (Cocoa_PlatformState*)platform_state;
    NSEvent* event;

    if (!ps) return 1;

    @autoreleasepool {
        do {
            event = [NSApp nextEventMatchingMask:NSEventMaskAny
                                      untilDate:[NSDate dateWithTimeIntervalSinceNow:0.0]
                                         inMode:NSDefaultRunLoopMode
                                        dequeue:YES];
            if (event) {
                [NSApp sendEvent:event];
            }
        } while (event);

        [NSApp updateWindows];
    }

    if (ps->window_count <= 0) ps->quit_requested = 1;
    return ps->quit_requested ? 1 : 0;
}

static double cocoa_time_seconds(void* platform_state)
{
    Cocoa_PlatformState* ps = (Cocoa_PlatformState*)platform_state;
    if (!ps) return 0.0;
    return cocoa_now_seconds(ps);
}

static void cocoa_sleep_milliseconds(void* platform_state, int ms)
{
    (void)platform_state;
    if (ms <= 0) return;
    usleep((useconds_t)ms * 1000);
}

static const Host_PlatformVTable g_cocoa_vt = {
    "cocoa",
    cocoa_init,
    cocoa_shutdown,
    cocoa_window_create,
    cocoa_window_destroy,
    cocoa_window_set_title,
    cocoa_window_get_client_size,
    cocoa_window_should_close,
    cocoa_window_query,
    cocoa_query,
    cocoa_poll_events,
    cocoa_time_seconds,
    cocoa_sleep_milliseconds
};

void hostaile_register_platform_cocoa(void)
{
    host_register_platform_backend(&g_cocoa_vt);
}

#else
#include "hostaile/hostaile_backend.h"
void hostaile_register_platform_cocoa(void) { }
#endif
