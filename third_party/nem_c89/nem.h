#ifndef NEM_H_INCLUDED
#define NEM_H_INCLUDED

/* Narrative Event Manager (NEM)
   - C89
   - No stdio/stdin
   - No OS/Windows dependencies

   This library manages narrative events (say, notify, menus/choices) in an engine-agnostic way.
   It does NOT render. It calls out to a presenter (text renderer / UI) provided by the host.

   Design goals:
   - Ren'Py-like script compatibility (Say/Menu semantics) without VN lock-in
   - Works for cutscenes, shooters (radio chatter), tutorials, logs, etc.
   - Backlog/history, auto-advance, skip, channels, actions back to script VM (e.g. RPYL)
*/

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h> /* size_t, NULL */

#define NEM_VERSION_MAJOR 0
#define NEM_VERSION_MINOR 1
#define NEM_VERSION_PATCH 0

#define NEM_TRUE 1
#define NEM_FALSE 0

typedef int nem_bool;

/* We avoid stdint.h for strict C89 portability. */
typedef unsigned long nem_u32;
typedef unsigned long nem_time_ms;

typedef enum nem_err {
    NEM_OK = 0,
    NEM_ERR_INVALID_ARGUMENT = 1,
    NEM_ERR_OUT_OF_MEMORY = 2,
    NEM_ERR_CAPACITY = 3,
    NEM_ERR_BUSY = 4,
    NEM_ERR_NOT_FOUND = 5,
    NEM_ERR_STATE = 6
} nem_err;

typedef enum nem_flow {
    NEM_FLOW_CONTINUE = 0,
    NEM_FLOW_WAIT = 1
} nem_flow;

typedef enum nem_state {
    NEM_STATE_IDLE = 0,
    NEM_STATE_SAY_ACTIVE = 1,
    NEM_STATE_MENU_ACTIVE = 2
} nem_state;

typedef enum nem_action_type {
    NEM_ACTION_NONE = 0,
    NEM_ACTION_JUMP = 1,
    NEM_ACTION_CALL = 2,
    NEM_ACTION_RETURN = 3,
    NEM_ACTION_SET = 4,
    NEM_ACTION_CUSTOM = 5
} nem_action_type;

typedef struct nem_action {
    nem_action_type type;
    const char* a;
    const char* b;
    nem_u32 u;
} nem_action;

/* Allocator (required). This avoids depending on malloc/free and keeps NEM usable on embedded/consoles. */
typedef void* (*nem_alloc_fn)(void* user, size_t size);
typedef void (*nem_free_fn)(void* user, void* ptr);

typedef struct nem_allocator {
    void* user;
    nem_alloc_fn alloc;
    nem_free_fn free;
} nem_allocator;

/* Channel policy controls how NEM treats events on a channel.
   - log_to_backlog: store in history (VN-style replay/backlog)
   - block: when true, say/menu will block script until resolved.
   - auto_advance: when true, say will continue automatically after a computed hold time.
   - cps: characters-per-second used to compute hold time after reveal.
*/
typedef struct nem_channel_policy {
    nem_bool log_to_backlog;
    nem_bool block;
    nem_bool auto_advance;
    nem_u32 cps;
    nem_time_ms min_hold_ms;
    nem_time_ms max_hold_ms;
} nem_channel_policy;

/* A speaker (Ren'Py-like Character) descriptor.
   NEM does not parse Ren'Py Character() expressions; the host can register mappings.
*/
typedef struct nem_speaker_desc {
    const char* id;            /* script id, e.g. "e" */
    const char* display_name;  /* shown name */
    const char* default_channel; /* e.g. "dialogue" */
    const char* voice_id;      /* optional */
    nem_u32 flags;             /* reserved */
} nem_speaker_desc;

/* Generic key/value metadata (optional). */
typedef struct nem_kv {
    const char* key;
    const char* value;
} nem_kv;

/* Say event (Ren'Py say statement). */
typedef struct nem_say_event {
    const char* who_id;       /* NULL for narration */
    const char* text;
    const char* channel;      /* NULL means derive from speaker/default */
    nem_u32 flags;

    const nem_kv* meta;
    size_t meta_count;

    /* Optional: script provenance (useful for rollback/backlog sync) */
    const char* source_label;
    nem_u32 source_line;
} nem_say_event;

/* Menu/choice event (Ren'Py menu statement).
   NEM is UI-agnostic; the host presents choices and calls nem_menu_select().
*/
typedef struct nem_menu_choice {
    const char* text;
    const char* target;   /* usually a label to jump to (preparser can generate) */
    const char* value;    /* optional value (for "set" style menus) */
    nem_bool enabled;
    nem_u32 flags;
} nem_menu_choice;

typedef struct nem_menu_event {
    const char* prompt; /* optional */
    const nem_menu_choice* choices;
    size_t choice_count;

    const char* result_var; /* optional: variable name to set to selected value/text */

    const char* channel;    /* optional (for presenting in same UI theme) */
    nem_u32 flags;

    const char* source_label;
    nem_u32 source_line;
} nem_menu_event;

/* Backlog entry view. Strings remain valid until the entry is evicted or context is destroyed. */
typedef struct nem_backlog_entry {
    nem_u32 seq;
    const char* channel;
    const char* who_id;
    const char* who_display;
    const char* text;
    nem_u32 flags;

    const char* source_label;
    nem_u32 source_line;
} nem_backlog_entry;

/* Presenter interface (implemented by host).
   - on_say_begin: start presenting the line (typewriter/subtitle/etc)
   - is_say_revealed: return true when all text is fully revealed (not necessarily dismissed)
   - reveal_all: request instant reveal (skip typing)
   - on_say_end: remove/commit line (if blocking)

   Menus:
   - on_menu_begin: show choices
   - on_menu_end: hide choices
*/
typedef struct nem_presenter {
    void* user;

    void (*on_say_begin)(void* user, const nem_say_event* ev, const char* who_display);
    nem_bool (*is_say_revealed)(void* user);
    void (*reveal_all)(void* user);
    void (*on_say_end)(void* user);

    void (*on_menu_begin)(void* user, const nem_menu_event* ev);
    void (*on_menu_end)(void* user);

    /* Optional hook when an entry is appended to backlog. */
    void (*on_backlog_append)(void* user, const nem_backlog_entry* entry);
} nem_presenter;

/* Config */
typedef struct nem_config {
    nem_allocator allocator;
    nem_presenter presenter;

    /* Capacities */
    size_t backlog_capacity; /* 0 disables backlog storage */
    size_t speaker_capacity;
    size_t channel_capacity;
    size_t action_capacity;

    /* Default policy (used when channel not found) */
    nem_channel_policy default_policy;

    /* Hard limits to guard memory usage */
    size_t max_text_bytes;      /* per say/menu string copy, 0 => unlimited (not recommended) */
    size_t max_id_bytes;        /* per id/channel/speaker string */
} nem_config;

/* Opaque context */
typedef struct nem_ctx nem_ctx;

/* Lifecycle */
nem_err nem_create(const nem_config* cfg, nem_ctx** out_ctx);
void nem_destroy(nem_ctx* ctx);

/* Policies */
nem_err nem_set_channel_policy(nem_ctx* ctx, const char* channel_id, const nem_channel_policy* policy);
nem_err nem_get_channel_policy(nem_ctx* ctx, const char* channel_id, nem_channel_policy* out_policy);

/* Speakers */
nem_err nem_register_speaker(nem_ctx* ctx, const nem_speaker_desc* speaker);
nem_err nem_get_speaker(nem_ctx* ctx, const char* speaker_id, nem_speaker_desc* out_speaker);

/* Event ingestion */
nem_flow nem_push_say(nem_ctx* ctx, const nem_say_event* ev, nem_err* out_err);
nem_flow nem_push_menu(nem_ctx* ctx, const nem_menu_event* ev, nem_err* out_err);

/* Pump/update */
void nem_update(nem_ctx* ctx, nem_time_ms dt_ms);

/* Inputs */
void nem_input_advance(nem_ctx* ctx); /* confirm/next */
void nem_input_skip(nem_ctx* ctx, nem_bool enable); /* fast-forward mode */
void nem_menu_select(nem_ctx* ctx, size_t choice_index);

/* Queries */
nem_state nem_get_state(const nem_ctx* ctx);
nem_bool nem_is_waiting(const nem_ctx* ctx);

/* Backlog */
size_t nem_backlog_count(const nem_ctx* ctx);
nem_err nem_backlog_get(const nem_ctx* ctx, size_t index_from_oldest, nem_backlog_entry* out_entry);
void nem_backlog_clear(nem_ctx* ctx);

/* Actions back to the host/script VM (e.g., apply these to RPYL).
   Returns NEM_TRUE if an action was written into out_action. */
nem_bool nem_poll_action(nem_ctx* ctx, nem_action* out_action);

#ifdef __cplusplus
}
#endif

#endif /* NEM_H_INCLUDED */
