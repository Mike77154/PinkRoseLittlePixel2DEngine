#ifndef VNRB_H
#define VNRB_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VNRB_VERSION_MAJOR 1u
#define VNRB_VERSION_MINOR 0u
#define VNRB_VERSION_PATCH 0u

#define VNRB_OK 0
#define VNRB_E_BAD_ARG (-1)
#define VNRB_E_BUFFER_SMALL (-2)
#define VNRB_E_EMPTY (-3)
#define VNRB_E_RANGE (-4)
#define VNRB_E_OLDEST (-5)
#define VNRB_E_NEWEST (-6)
#define VNRB_E_FENCE (-7)
#define VNRB_E_OVERFLOW (-8)

#define VNRB_KIND_NONE 0u
#define VNRB_KIND_LINE 1u
#define VNRB_KIND_PAGE 2u
#define VNRB_KIND_CHOICE_OPEN 3u
#define VNRB_KIND_CHOICE_PICK 4u
#define VNRB_KIND_SCENE_JUMP 5u
#define VNRB_KIND_SAVEPOINT 6u
#define VNRB_KIND_BACKLOG 7u
#define VNRB_KIND_CUSTOM 65535u

#define VNRB_MARK_USER_VISIBLE 0x00000001UL
#define VNRB_MARK_FENCE_BEFORE 0x00000002UL
#define VNRB_MARK_CLEAR_BEFORE 0x00000004UL
#define VNRB_MARK_CHOICE 0x00000008UL
#define VNRB_MARK_AUTOMODE 0x00000010UL
#define VNRB_MARK_SKIPMODE 0x00000020UL
#define VNRB_MARK_AUDIO_SYNC 0x00000040UL
#define VNRB_MARK_SCRIPT_SYNC 0x00000080UL
#define VNRB_MARK_CUSTOM0 0x01000000UL
#define VNRB_MARK_CUSTOM1 0x02000000UL
#define VNRB_MARK_CUSTOM2 0x04000000UL
#define VNRB_MARK_CUSTOM3 0x08000000UL

#define VNRB_EVENT_NONE 0u
#define VNRB_EVENT_ADVANCE 1u
#define VNRB_EVENT_CHOICE 2u
#define VNRB_EVENT_JUMP 3u
#define VNRB_EVENT_AUTO_TOGGLE 4u
#define VNRB_EVENT_SKIP_TOGGLE 5u
#define VNRB_EVENT_MENU 6u
#define VNRB_EVENT_CUSTOM 65535u

#define VNRB_ULONG_MAX_VALUE (~0UL)

typedef unsigned char VNRB_Byte;
typedef unsigned int VNRB_UInt;
typedef unsigned long VNRB_ULong;
typedef int VNRB_Result;

typedef struct VNRB_Mark {
    VNRB_ULong sequence;
    VNRB_ULong branch;
    VNRB_ULong frame;
    VNRB_ULong scene_id;
    VNRB_ULong node_id;
    VNRB_ULong line_id;
    VNRB_ULong text_id;
    VNRB_ULong actor_id;
    VNRB_ULong choice_id;
    VNRB_ULong choice_index;
    VNRB_ULong user0;
    VNRB_ULong user1;
    VNRB_UInt kind;
    VNRB_ULong flags;
} VNRB_Mark;

typedef struct VNRB_Config {
    VNRB_Mark *marks;
    void *snapshots;
    VNRB_UInt capacity;
    VNRB_ULong state_size;
    VNRB_ULong snapshot_bytes;
    VNRB_ULong flags;
} VNRB_Config;

typedef struct VNRB {
    VNRB_Mark *marks;
    VNRB_Byte *snapshots;
    VNRB_UInt capacity;
    VNRB_UInt head;
    VNRB_UInt count;
    VNRB_UInt cursor;
    VNRB_ULong state_size;
    VNRB_ULong snapshot_bytes;
    VNRB_ULong next_sequence;
    VNRB_ULong branch;
    VNRB_ULong flags;
} VNRB;

typedef struct VNRB_Event {
    VNRB_ULong sequence;
    VNRB_ULong branch;
    VNRB_ULong frame;
    VNRB_UInt type;
    VNRB_ULong flags;
    VNRB_ULong a;
    VNRB_ULong b;
    VNRB_ULong c;
    VNRB_ULong d;
} VNRB_Event;

typedef struct VNRB_Log_Config {
    VNRB_Event *events;
    VNRB_UInt capacity;
} VNRB_Log_Config;

typedef struct VNRB_Log {
    VNRB_Event *events;
    VNRB_UInt capacity;
    VNRB_UInt head;
    VNRB_UInt count;
    VNRB_ULong next_sequence;
} VNRB_Log;

VNRB_ULong vnrb_required_snapshot_bytes(VNRB_UInt capacity,
                                        VNRB_ULong state_size);
const char *vnrb_result_name(VNRB_Result result);
void vnrb_zero_mark(VNRB_Mark *mark_out);

VNRB_Result vnrb_init(VNRB *rb, const VNRB_Config *config);
void vnrb_clear(VNRB *rb);
VNRB_Result vnrb_commit(VNRB *rb, const void *state,
                        const VNRB_Mark *mark);
VNRB_Result vnrb_restore_current(const VNRB *rb, void *state_out);
VNRB_Result vnrb_restore_to(VNRB *rb, void *state_out, VNRB_UInt index);
VNRB_Result vnrb_step_back(VNRB *rb, void *state_out);
VNRB_Result vnrb_step_forward(VNRB *rb, void *state_out);
VNRB_Result vnrb_seek_newest(VNRB *rb, void *state_out);
VNRB_Result vnrb_prune_before_cursor(VNRB *rb);

int vnrb_can_step_back(const VNRB *rb);
int vnrb_can_step_forward(const VNRB *rb);
VNRB_UInt vnrb_count(const VNRB *rb);
VNRB_UInt vnrb_capacity(const VNRB *rb);
VNRB_UInt vnrb_cursor(const VNRB *rb);
VNRB_ULong vnrb_branch(const VNRB *rb);
VNRB_ULong vnrb_next_sequence(const VNRB *rb);

VNRB_Result vnrb_get_mark(const VNRB *rb, VNRB_UInt index,
                          VNRB_Mark *mark_out);
VNRB_Result vnrb_current_mark(const VNRB *rb, VNRB_Mark *mark_out);
VNRB_Result vnrb_newest_mark(const VNRB *rb, VNRB_Mark *mark_out);
VNRB_Result vnrb_find_prev_kind(const VNRB *rb, VNRB_UInt kind,
                                VNRB_UInt *index_out,
                                VNRB_Mark *mark_out);
VNRB_Result vnrb_find_prev_flags(const VNRB *rb,
                                 VNRB_ULong any_flags,
                                 VNRB_ULong all_flags,
                                 VNRB_UInt *index_out,
                                 VNRB_Mark *mark_out);

VNRB_Result vnrb_log_init(VNRB_Log *log,
                          const VNRB_Log_Config *config);
void vnrb_log_clear(VNRB_Log *log);
VNRB_Result vnrb_log_push(VNRB_Log *log, const VNRB_Event *event);
VNRB_Result vnrb_log_get(const VNRB_Log *log, VNRB_UInt index,
                         VNRB_Event *event_out);
VNRB_Result vnrb_log_newest(const VNRB_Log *log, VNRB_Event *event_out);
VNRB_Result vnrb_log_trim_after(VNRB_Log *log, VNRB_ULong sequence);
VNRB_UInt vnrb_log_count(const VNRB_Log *log);
VNRB_UInt vnrb_log_capacity(const VNRB_Log *log);

#ifdef __cplusplus
}
#endif

#endif
