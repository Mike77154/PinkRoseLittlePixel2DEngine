#include "nem.h"

#include <string.h> /* strlen, memcpy, memcmp */

/* Internal helpers */

#ifndef NEM__MIN
#define NEM__MIN(a,b) ((a) < (b) ? (a) : (b))
#endif

#ifndef NEM__MAX
#define NEM__MAX(a,b) ((a) > (b) ? (a) : (b))
#endif

struct nem_speaker_rec {
    char* id;
    char* display_name;
    char* default_channel;
    char* voice_id;
    nem_u32 flags;
};

struct nem_channel_rec {
    char* id;
    nem_channel_policy policy;
};

struct nem_line {
    nem_u32 seq;
    char* channel;
    char* who_id;
    char* who_display;
    char* text;
    nem_u32 flags;
    char* source_label;
    nem_u32 source_line;
};

struct nem_menu_choice_rec {
    char* text;
    char* target;
    char* value;
    nem_bool enabled;
    nem_u32 flags;
};

struct nem_menu_rec {
    char* prompt;
    char* channel;
    char* result_var;

    struct nem_menu_choice_rec* choices;
    size_t choice_count;

    nem_u32 flags;
    char* source_label;
    nem_u32 source_line;
};

struct nem_ctx {
    nem_allocator a;
    nem_presenter p;

    nem_channel_policy default_policy;

    size_t max_text_bytes;
    size_t max_id_bytes;

    nem_state state;
    nem_bool waiting;
    nem_bool skip_mode;

    /* input latches */
    nem_bool input_advance;

    nem_u32 seq_counter;

    /* Active say */
    struct nem_line* active_line;
    nem_time_ms active_hold_ms;
    nem_time_ms active_elapsed_ms;
    nem_bool active_revealed;

    /* Active menu */
    struct nem_menu_rec* active_menu;

    /* Backlog ring (pointers to allocated nem_line) */
    struct nem_line** backlog;
    size_t backlog_cap;
    size_t backlog_len;
    size_t backlog_head; /* index of oldest */

    /* Speakers */
    struct nem_speaker_rec** speakers;
    size_t speaker_cap;
    size_t speaker_len;

    /* Channels */
    struct nem_channel_rec** channels;
    size_t channel_cap;
    size_t channel_len;

    /* Actions ring */
    nem_action* actions;
    size_t action_cap;
    size_t action_len;
    size_t action_head;
};

static void* nem__alloc(nem_ctx* ctx, size_t sz) {
    if (!ctx || !ctx->a.alloc || sz == 0) return NULL;
    return ctx->a.alloc(ctx->a.user, sz);
}

static void nem__free(nem_ctx* ctx, void* p) {
    if (!ctx || !ctx->a.free || !p) return;
    ctx->a.free(ctx->a.user, p);
}

static size_t nem__safe_len(const char* s, size_t hard_limit) {
    size_t n;
    size_t lim;

    if (!s) return 0;

    lim = hard_limit;
    if (lim == 0) {
        /* unlimited */
        return (size_t)strlen(s);
    }

    n = 0;
    while (s[n] != '\0' && n < lim) {
        n++;
    }
    return n;
}

static char* nem__strdup_limited(nem_ctx* ctx, const char* s, size_t max_bytes, nem_err* out_err) {
    size_t len;
    char* dst;

    if (out_err) *out_err = NEM_OK;

    if (!s) {
        dst = (char*)nem__alloc(ctx, 1);
        if (!dst) {
            if (out_err) *out_err = NEM_ERR_OUT_OF_MEMORY;
            return NULL;
        }
        dst[0] = '\0';
        return dst;
    }

    len = nem__safe_len(s, max_bytes);

    /* If we hit hard limit, we still allocate exactly that slice and ensure NUL termination. */
    dst = (char*)nem__alloc(ctx, len + 1);
    if (!dst) {
        if (out_err) *out_err = NEM_ERR_OUT_OF_MEMORY;
        return NULL;
    }
    if (len > 0) {
        (void)memcpy(dst, s, len);
    }
    dst[len] = '\0';
    return dst;
}

static nem_bool nem__streq(const char* a, const char* b) {
    size_t la;
    size_t lb;
    if (a == b) return NEM_TRUE;
    if (!a || !b) return NEM_FALSE;
    la = (size_t)strlen(a);
    lb = (size_t)strlen(b);
    if (la != lb) return NEM_FALSE;
    if (la == 0) return NEM_TRUE;
    return (memcmp(a, b, la) == 0) ? NEM_TRUE : NEM_FALSE;
}

static struct nem_speaker_rec* nem__find_speaker(nem_ctx* ctx, const char* id) {
    size_t i;
    if (!ctx || !id) return NULL;
    for (i = 0; i < ctx->speaker_len; i++) {
        if (ctx->speakers[i] && nem__streq(ctx->speakers[i]->id, id)) {
            return ctx->speakers[i];
        }
    }
    return NULL;
}

static struct nem_channel_rec* nem__find_channel(nem_ctx* ctx, const char* id) {
    size_t i;
    if (!ctx || !id) return NULL;
    for (i = 0; i < ctx->channel_len; i++) {
        if (ctx->channels[i] && nem__streq(ctx->channels[i]->id, id)) {
            return ctx->channels[i];
        }
    }
    return NULL;
}

static nem_channel_policy nem__resolve_policy(nem_ctx* ctx, const char* channel_id) {
    struct nem_channel_rec* ch;
    nem_channel_policy p;

    p = ctx->default_policy;
    if (!channel_id) return p;
    ch = nem__find_channel(ctx, channel_id);
    if (ch) return ch->policy;
    return p;
}

static const char* nem__resolve_channel_id(nem_ctx* ctx, const nem_say_event* ev) {
    struct nem_speaker_rec* sp;
    if (!ctx || !ev) return NULL;

    if (ev->channel && ev->channel[0] != '\0') return ev->channel;

    if (ev->who_id && ev->who_id[0] != '\0') {
        sp = nem__find_speaker(ctx, ev->who_id);
        if (sp && sp->default_channel && sp->default_channel[0] != '\0') {
            return sp->default_channel;
        }
        return "dialogue";
    }

    return "narration";
}

static const char* nem__resolve_who_display(nem_ctx* ctx, const nem_say_event* ev) {
    struct nem_speaker_rec* sp;
    if (!ctx || !ev) return "";
    if (!ev->who_id || ev->who_id[0] == '\0') return "";

    sp = nem__find_speaker(ctx, ev->who_id);
    if (sp && sp->display_name) return sp->display_name;

    return ev->who_id;
}

static nem_time_ms nem__compute_hold_ms(nem_ctx* ctx, const nem_channel_policy* pol, const char* text) {
    size_t len;
    nem_time_ms ms;
    nem_u32 cps;

    if (!ctx || !pol || !text) return 0;

    cps = pol->cps;
    if (cps == 0) cps = 30;

    len = (size_t)strlen(text);

    /* Basic heuristic: min_hold + (len / cps) seconds. */
    ms = pol->min_hold_ms;
    if (len > 0) {
        ms += (nem_time_ms)((len * 1000UL) / (nem_time_ms)cps);
    }

    if (pol->max_hold_ms > 0) {
        if (ms > pol->max_hold_ms) ms = pol->max_hold_ms;
    }
    return ms;
}

static void nem__evict_oldest_backlog(nem_ctx* ctx) {
    struct nem_line* line;
    if (!ctx || ctx->backlog_len == 0 || ctx->backlog_cap == 0) return;

    line = ctx->backlog[ctx->backlog_head];
    ctx->backlog[ctx->backlog_head] = NULL;
    ctx->backlog_head = (ctx->backlog_head + 1) % ctx->backlog_cap;
    ctx->backlog_len--;

    if (line) {
        /* line is one allocation block; free it. */
        nem__free(ctx, line);
    }
}

static void nem__append_backlog(nem_ctx* ctx, struct nem_line* line, const nem_channel_policy* pol) {
    size_t idx;

    if (!ctx || !line || !pol) return;
    if (ctx->backlog_cap == 0) return;
    if (!pol->log_to_backlog) return;

    if (ctx->backlog_len == ctx->backlog_cap) {
        nem__evict_oldest_backlog(ctx);
    }

    idx = (ctx->backlog_head + ctx->backlog_len) % ctx->backlog_cap;
    ctx->backlog[idx] = line;
    ctx->backlog_len++;

    if (ctx->p.on_backlog_append) {
        nem_backlog_entry e;
        e.seq = line->seq;
        e.channel = line->channel;
        e.who_id = line->who_id;
        e.who_display = line->who_display;
        e.text = line->text;
        e.flags = line->flags;
        e.source_label = line->source_label;
        e.source_line = line->source_line;
        ctx->p.on_backlog_append(ctx->p.user, &e);
    }
}

static nem_bool nem__actions_push(nem_ctx* ctx, const nem_action* a) {
    size_t idx;

    if (!ctx || !a) return NEM_FALSE;
    if (ctx->action_cap == 0) return NEM_FALSE;
    if (ctx->action_len == ctx->action_cap) return NEM_FALSE;

    idx = (ctx->action_head + ctx->action_len) % ctx->action_cap;
    ctx->actions[idx] = *a;
    ctx->action_len++;
    return NEM_TRUE;
}

static nem_bool nem__is_line_in_backlog(nem_ctx* ctx, struct nem_line* line) {
    size_t i;
    if (!ctx || !line) return NEM_FALSE;
    if (!ctx->backlog || ctx->backlog_cap == 0) return NEM_FALSE;
    for (i = 0; i < ctx->backlog_cap; i++) {
        if (ctx->backlog[i] == line) return NEM_TRUE;
    }
    return NEM_FALSE;
}

static void nem__end_active_say(nem_ctx* ctx) {
    if (!ctx) return;

    if (ctx->active_line) {
        if (ctx->p.on_say_end) {
            ctx->p.on_say_end(ctx->p.user);
        }
        /* Note: active_line might also be in backlog. If logged, backlog holds ownership.
           We only free if it wasn't appended. We detect this by checking if it's present in backlog.
           Simpler: do not free here; instead, allocate a separate active_line copy when not logging.
           For robustness, we always append to backlog only when policy says so; otherwise free here.
        */
    }

    ctx->state = NEM_STATE_IDLE;
    ctx->waiting = NEM_FALSE;
    ctx->active_hold_ms = 0;
    ctx->active_elapsed_ms = 0;
    ctx->active_revealed = NEM_FALSE;

    /* If the line is not stored in backlog, free it now. */
    if (ctx->active_line) {
        if (!nem__is_line_in_backlog(ctx, ctx->active_line)) {
            nem__free(ctx, ctx->active_line);
        }
        ctx->active_line = NULL;
    }
}

static void nem__end_active_menu(nem_ctx* ctx) {
    size_t i;

    if (!ctx) return;

    if (ctx->p.on_menu_end) {
        ctx->p.on_menu_end(ctx->p.user);
    }

    if (ctx->active_menu) {
        if (ctx->active_menu->choices) {
            for (i = 0; i < ctx->active_menu->choice_count; i++) {
                /* All choice strings live in a single allocation? Here each choice string is in menu block.
                   In this implementation, menu and its choices are separate allocations.
                   We'll free menu->choices first, then menu.
                */
            }
            nem__free(ctx, ctx->active_menu->choices);
            ctx->active_menu->choices = NULL;
        }
        nem__free(ctx, ctx->active_menu);
        ctx->active_menu = NULL;
    }

    ctx->state = NEM_STATE_IDLE;
    ctx->waiting = NEM_FALSE;
}

nem_err nem_create(const nem_config* cfg, nem_ctx** out_ctx) {
    nem_ctx* ctx;

    if (out_ctx) *out_ctx = NULL;
    if (!cfg || !out_ctx) return NEM_ERR_INVALID_ARGUMENT;
    if (!cfg->allocator.alloc || !cfg->allocator.free) return NEM_ERR_INVALID_ARGUMENT;

    ctx = (nem_ctx*)cfg->allocator.alloc(cfg->allocator.user, sizeof(nem_ctx));
    if (!ctx) return NEM_ERR_OUT_OF_MEMORY;

    /* Zero initialize manually (avoid memset dependency? string.h already included, but ok) */
    (void)memset(ctx, 0, sizeof(nem_ctx));

    ctx->a = cfg->allocator;
    ctx->p = cfg->presenter;

    ctx->default_policy = cfg->default_policy;
    ctx->max_text_bytes = cfg->max_text_bytes;
    ctx->max_id_bytes = cfg->max_id_bytes;

    ctx->state = NEM_STATE_IDLE;
    ctx->waiting = NEM_FALSE;
    ctx->skip_mode = NEM_FALSE;

    ctx->seq_counter = 0;

    /* Backlog */
    ctx->backlog_cap = cfg->backlog_capacity;
    if (ctx->backlog_cap > 0) {
        ctx->backlog = (struct nem_line**)nem__alloc(ctx, sizeof(struct nem_line*) * ctx->backlog_cap);
        if (!ctx->backlog) {
            nem_destroy(ctx);
            return NEM_ERR_OUT_OF_MEMORY;
        }
        (void)memset(ctx->backlog, 0, sizeof(struct nem_line*) * ctx->backlog_cap);
    }

    /* Speakers */
    ctx->speaker_cap = cfg->speaker_capacity;
    if (ctx->speaker_cap > 0) {
        ctx->speakers = (struct nem_speaker_rec**)nem__alloc(ctx, sizeof(struct nem_speaker_rec*) * ctx->speaker_cap);
        if (!ctx->speakers) {
            nem_destroy(ctx);
            return NEM_ERR_OUT_OF_MEMORY;
        }
        (void)memset(ctx->speakers, 0, sizeof(struct nem_speaker_rec*) * ctx->speaker_cap);
    }

    /* Channels */
    ctx->channel_cap = cfg->channel_capacity;
    if (ctx->channel_cap > 0) {
        ctx->channels = (struct nem_channel_rec**)nem__alloc(ctx, sizeof(struct nem_channel_rec*) * ctx->channel_cap);
        if (!ctx->channels) {
            nem_destroy(ctx);
            return NEM_ERR_OUT_OF_MEMORY;
        }
        (void)memset(ctx->channels, 0, sizeof(struct nem_channel_rec*) * ctx->channel_cap);
    }

    /* Actions */
    ctx->action_cap = cfg->action_capacity;
    if (ctx->action_cap > 0) {
        ctx->actions = (nem_action*)nem__alloc(ctx, sizeof(nem_action) * ctx->action_cap);
        if (!ctx->actions) {
            nem_destroy(ctx);
            return NEM_ERR_OUT_OF_MEMORY;
        }
        (void)memset(ctx->actions, 0, sizeof(nem_action) * ctx->action_cap);
    }

    /* Provide a couple of common default channels if capacity allows.
       Caller can override policies later.
    */
    if (ctx->channel_cap >= 4) {
        nem_channel_policy pol;

        pol = ctx->default_policy;
        (void)nem_set_channel_policy(ctx, "dialogue", &pol);

        pol = ctx->default_policy;
        (void)nem_set_channel_policy(ctx, "narration", &pol);

        pol = ctx->default_policy;
        pol.block = NEM_FALSE;
        pol.auto_advance = NEM_TRUE;
        pol.log_to_backlog = NEM_TRUE;
        (void)nem_set_channel_policy(ctx, "radio", &pol);

        pol = ctx->default_policy;
        pol.block = NEM_FALSE;
        pol.auto_advance = NEM_FALSE;
        pol.log_to_backlog = NEM_FALSE;
        (void)nem_set_channel_policy(ctx, "system", &pol);
    }

    *out_ctx = ctx;
    return NEM_OK;
}

void nem_destroy(nem_ctx* ctx) {
    size_t i;

    if (!ctx) return;

    /* End active presentation */
    if (ctx->state == NEM_STATE_SAY_ACTIVE) {
        /* Best effort cleanup */
        if (ctx->p.on_say_end) {
            ctx->p.on_say_end(ctx->p.user);
        }
    }
    if (ctx->state == NEM_STATE_MENU_ACTIVE) {
        if (ctx->p.on_menu_end) {
            ctx->p.on_menu_end(ctx->p.user);
        }
    }

    /* Free active objects if any */
    if (ctx->active_line) {
        if (!nem__is_line_in_backlog(ctx, ctx->active_line)) {
            nem__free(ctx, ctx->active_line);
        }
        ctx->active_line = NULL;
    }
    if (ctx->active_menu) {
        if (ctx->active_menu->choices) {
            nem__free(ctx, ctx->active_menu->choices);
            ctx->active_menu->choices = NULL;
        }
        nem__free(ctx, ctx->active_menu);
        ctx->active_menu = NULL;
    }

    /* Backlog entries */
    if (ctx->backlog) {
        for (i = 0; i < ctx->backlog_cap; i++) {
            if (ctx->backlog[i]) {
                nem__free(ctx, ctx->backlog[i]);
                ctx->backlog[i] = NULL;
            }
        }
        nem__free(ctx, ctx->backlog);
        ctx->backlog = NULL;
    }

    /* Speakers */
    if (ctx->speakers) {
        for (i = 0; i < ctx->speaker_len; i++) {
            if (ctx->speakers[i]) {
                nem__free(ctx, ctx->speakers[i]);
                ctx->speakers[i] = NULL;
            }
        }
        nem__free(ctx, ctx->speakers);
        ctx->speakers = NULL;
    }

    /* Channels */
    if (ctx->channels) {
        for (i = 0; i < ctx->channel_len; i++) {
            if (ctx->channels[i]) {
                nem__free(ctx, ctx->channels[i]);
                ctx->channels[i] = NULL;
            }
        }
        nem__free(ctx, ctx->channels);
        ctx->channels = NULL;
    }

    /* Actions */
    if (ctx->actions) {
        nem__free(ctx, ctx->actions);
        ctx->actions = NULL;
    }

    /* Finally free ctx */
    ctx->a.free(ctx->a.user, ctx);
}

nem_err nem_set_channel_policy(nem_ctx* ctx, const char* channel_id, const nem_channel_policy* policy) {
    struct nem_channel_rec* ch;
    nem_err err;

    if (!ctx || !channel_id || !policy) return NEM_ERR_INVALID_ARGUMENT;
    if (channel_id[0] == '\0') return NEM_ERR_INVALID_ARGUMENT;

    ch = nem__find_channel(ctx, channel_id);
    if (ch) {
        ch->policy = *policy;
        return NEM_OK;
    }

    if (ctx->channel_len >= ctx->channel_cap) return NEM_ERR_CAPACITY;

    /* Allocate a channel record as one block: struct + id string. */
    {
        size_t id_len;
        size_t total;
        char* base;

        id_len = nem__safe_len(channel_id, ctx->max_id_bytes);
        total = sizeof(struct nem_channel_rec) + (id_len + 1);

        base = (char*)nem__alloc(ctx, total);
        if (!base) return NEM_ERR_OUT_OF_MEMORY;

        ch = (struct nem_channel_rec*)base;
        base += sizeof(struct nem_channel_rec);

        ch->id = base;
        if (id_len > 0) {
            (void)memcpy(ch->id, channel_id, id_len);
        }
        ch->id[id_len] = '\0';

        ch->policy = *policy;

        ctx->channels[ctx->channel_len++] = ch;
    }

    err = NEM_OK;
    return err;
}

nem_err nem_get_channel_policy(nem_ctx* ctx, const char* channel_id, nem_channel_policy* out_policy) {
    struct nem_channel_rec* ch;
    if (!ctx || !out_policy) return NEM_ERR_INVALID_ARGUMENT;
    if (!channel_id) {
        *out_policy = ctx->default_policy;
        return NEM_OK;
    }
    ch = nem__find_channel(ctx, channel_id);
    if (!ch) return NEM_ERR_NOT_FOUND;
    *out_policy = ch->policy;
    return NEM_OK;
}

nem_err nem_register_speaker(nem_ctx* ctx, const nem_speaker_desc* speaker) {
    struct nem_speaker_rec* sp;

    if (!ctx || !speaker || !speaker->id) return NEM_ERR_INVALID_ARGUMENT;
    if (speaker->id[0] == '\0') return NEM_ERR_INVALID_ARGUMENT;

    sp = nem__find_speaker(ctx, speaker->id);
    if (sp) {
        /* Update in place: allocate a new record and replace for simplicity (keeps one-block layout).
           This is safe but may temporarily use more memory.
        */
        /* For now: treat as capacity error to keep implementation compact. */
        return NEM_ERR_BUSY;
    }

    if (ctx->speaker_len >= ctx->speaker_cap) return NEM_ERR_CAPACITY;

    {
        size_t id_len;
        size_t dn_len;
        size_t ch_len;
        size_t v_len;
        size_t total;
        char* base;
        char* cur;

        id_len = nem__safe_len(speaker->id, ctx->max_id_bytes);
        dn_len = nem__safe_len(speaker->display_name ? speaker->display_name : "", ctx->max_text_bytes);
        ch_len = nem__safe_len(speaker->default_channel ? speaker->default_channel : "", ctx->max_id_bytes);
        v_len = nem__safe_len(speaker->voice_id ? speaker->voice_id : "", ctx->max_id_bytes);

        total = sizeof(struct nem_speaker_rec) + (id_len + 1) + (dn_len + 1) + (ch_len + 1) + (v_len + 1);

        base = (char*)nem__alloc(ctx, total);
        if (!base) return NEM_ERR_OUT_OF_MEMORY;

        sp = (struct nem_speaker_rec*)base;
        cur = base + sizeof(struct nem_speaker_rec);

        sp->id = cur;
        if (id_len > 0) (void)memcpy(sp->id, speaker->id, id_len);
        sp->id[id_len] = '\0';
        cur += id_len + 1;

        sp->display_name = cur;
        if (dn_len > 0 && speaker->display_name) (void)memcpy(sp->display_name, speaker->display_name, dn_len);
        sp->display_name[dn_len] = '\0';
        cur += dn_len + 1;

        sp->default_channel = cur;
        if (ch_len > 0 && speaker->default_channel) (void)memcpy(sp->default_channel, speaker->default_channel, ch_len);
        sp->default_channel[ch_len] = '\0';
        cur += ch_len + 1;

        sp->voice_id = cur;
        if (v_len > 0 && speaker->voice_id) (void)memcpy(sp->voice_id, speaker->voice_id, v_len);
        sp->voice_id[v_len] = '\0';
        cur += v_len + 1;

        sp->flags = speaker->flags;

        ctx->speakers[ctx->speaker_len++] = sp;
    }

    return NEM_OK;
}

nem_err nem_get_speaker(nem_ctx* ctx, const char* speaker_id, nem_speaker_desc* out_speaker) {
    struct nem_speaker_rec* sp;
    if (!ctx || !speaker_id || !out_speaker) return NEM_ERR_INVALID_ARGUMENT;
    sp = nem__find_speaker(ctx, speaker_id);
    if (!sp) return NEM_ERR_NOT_FOUND;

    out_speaker->id = sp->id;
    out_speaker->display_name = sp->display_name;
    out_speaker->default_channel = sp->default_channel;
    out_speaker->voice_id = sp->voice_id;
    out_speaker->flags = sp->flags;
    return NEM_OK;
}

static struct nem_line* nem__line_create(nem_ctx* ctx, const nem_say_event* ev, const char* channel_id, const char* who_display, nem_err* out_err) {
    size_t ch_len;
    size_t who_len;
    size_t who_disp_len;
    size_t txt_len;
    size_t lab_len;
    size_t total;

    char* base;
    char* cur;
    struct nem_line* line;

    nem_err err;

    if (out_err) *out_err = NEM_OK;
    if (!ctx || !ev || !channel_id || !who_display) {
        if (out_err) *out_err = NEM_ERR_INVALID_ARGUMENT;
        return NULL;
    }

    err = NEM_OK;

    ch_len = nem__safe_len(channel_id, ctx->max_id_bytes);
    who_len = nem__safe_len(ev->who_id ? ev->who_id : "", ctx->max_id_bytes);
    who_disp_len = nem__safe_len(who_display, ctx->max_text_bytes);
    txt_len = nem__safe_len(ev->text ? ev->text : "", ctx->max_text_bytes);
    lab_len = nem__safe_len(ev->source_label ? ev->source_label : "", ctx->max_id_bytes);

    total = sizeof(struct nem_line) + (ch_len + 1) + (who_len + 1) + (who_disp_len + 1) + (txt_len + 1) + (lab_len + 1);

    base = (char*)nem__alloc(ctx, total);
    if (!base) {
        if (out_err) *out_err = NEM_ERR_OUT_OF_MEMORY;
        return NULL;
    }

    line = (struct nem_line*)base;
    cur = base + sizeof(struct nem_line);

    line->seq = ++ctx->seq_counter;

    line->channel = cur;
    if (ch_len > 0) (void)memcpy(line->channel, channel_id, ch_len);
    line->channel[ch_len] = '\0';
    cur += ch_len + 1;

    line->who_id = cur;
    if (who_len > 0 && ev->who_id) (void)memcpy(line->who_id, ev->who_id, who_len);
    line->who_id[who_len] = '\0';
    cur += who_len + 1;

    line->who_display = cur;
    if (who_disp_len > 0) (void)memcpy(line->who_display, who_display, who_disp_len);
    line->who_display[who_disp_len] = '\0';
    cur += who_disp_len + 1;

    line->text = cur;
    if (txt_len > 0 && ev->text) (void)memcpy(line->text, ev->text, txt_len);
    line->text[txt_len] = '\0';
    cur += txt_len + 1;

    line->flags = ev->flags;

    line->source_label = cur;
    if (lab_len > 0 && ev->source_label) (void)memcpy(line->source_label, ev->source_label, lab_len);
    line->source_label[lab_len] = '\0';
    cur += lab_len + 1;

    line->source_line = ev->source_line;

    if (out_err) *out_err = err;
    return line;
}

nem_flow nem_push_say(nem_ctx* ctx, const nem_say_event* ev, nem_err* out_err) {
    const char* channel_id;
    const char* who_display;
    nem_channel_policy pol;
    struct nem_line* line;

    nem_flow flow;
    nem_err err;

    if (out_err) *out_err = NEM_OK;

    if (!ctx || !ev || !ev->text) {
        if (out_err) *out_err = NEM_ERR_INVALID_ARGUMENT;
        return NEM_FLOW_CONTINUE;
    }

    if (ctx->state != NEM_STATE_IDLE) {
        /* Script should not push while blocked. */
        if (out_err) *out_err = NEM_ERR_BUSY;
        return NEM_FLOW_WAIT;
    }

    channel_id = nem__resolve_channel_id(ctx, ev);
    who_display = nem__resolve_who_display(ctx, ev);
    pol = nem__resolve_policy(ctx, channel_id);

    line = nem__line_create(ctx, ev, channel_id, who_display, &err);
    if (!line) {
        if (out_err) *out_err = err;
        return NEM_FLOW_CONTINUE;
    }

    /* Backlog append (takes ownership). */
    nem__append_backlog(ctx, line, &pol);

    /* Present */
    if (ctx->p.on_say_begin) {
        ctx->p.on_say_begin(ctx->p.user, ev, who_display);
    }

    /* Non-blocking say: fire-and-forget. */
    if (!pol.block) {
        /* If not stored in backlog, free it immediately. */
        if (!pol.log_to_backlog) {
            nem__free(ctx, line);
        }
        if (out_err) *out_err = NEM_OK;
        return NEM_FLOW_CONTINUE;
    }

    /* Blocking say: become active and wait. */
    ctx->state = NEM_STATE_SAY_ACTIVE;
    ctx->waiting = NEM_TRUE;
    ctx->active_line = line;
    ctx->active_elapsed_ms = 0;
    ctx->active_revealed = NEM_FALSE;

    /* In skip mode, request reveal immediately. */
    if (ctx->skip_mode && ctx->p.reveal_all) {
        ctx->p.reveal_all(ctx->p.user);
    }

    /* Hold is computed once we are revealed; but precompute a baseline now for simplicity. */
    ctx->active_hold_ms = nem__compute_hold_ms(ctx, &pol, line->text);

    /* If auto_advance disabled, hold_ms is ignored until user advances.
       If skip mode enabled, treat as 0 hold.
    */
    if (!pol.auto_advance) {
        ctx->active_hold_ms = 0;
    }
    if (ctx->skip_mode) {
        ctx->active_hold_ms = 0;
    }

    flow = NEM_FLOW_WAIT;
    if (out_err) *out_err = NEM_OK;
    return flow;
}

static struct nem_menu_rec* nem__menu_create(nem_ctx* ctx, const nem_menu_event* ev, nem_err* out_err) {
    struct nem_menu_rec* m;
    struct nem_menu_choice_rec* cr;
    size_t i;

    size_t prompt_len;
    size_t ch_len;
    size_t var_len;
    size_t lab_len;

    size_t total;
    char* base;
    char* cur;

    if (out_err) *out_err = NEM_OK;
    if (!ctx || !ev || !ev->choices || ev->choice_count == 0) {
        if (out_err) *out_err = NEM_ERR_INVALID_ARGUMENT;
        return NULL;
    }

    prompt_len = nem__safe_len(ev->prompt ? ev->prompt : "", ctx->max_text_bytes);
    ch_len = nem__safe_len(ev->channel ? ev->channel : "", ctx->max_id_bytes);
    var_len = nem__safe_len(ev->result_var ? ev->result_var : "", ctx->max_id_bytes);
    lab_len = nem__safe_len(ev->source_label ? ev->source_label : "", ctx->max_id_bytes);

    total = sizeof(struct nem_menu_rec) + (prompt_len + 1) + (ch_len + 1) + (var_len + 1) + (lab_len + 1);

    base = (char*)nem__alloc(ctx, total);
    if (!base) {
        if (out_err) *out_err = NEM_ERR_OUT_OF_MEMORY;
        return NULL;
    }

    m = (struct nem_menu_rec*)base;
    cur = base + sizeof(struct nem_menu_rec);

    m->prompt = cur;
    if (prompt_len > 0 && ev->prompt) (void)memcpy(m->prompt, ev->prompt, prompt_len);
    m->prompt[prompt_len] = '\0';
    cur += prompt_len + 1;

    m->channel = cur;
    if (ch_len > 0 && ev->channel) (void)memcpy(m->channel, ev->channel, ch_len);
    m->channel[ch_len] = '\0';
    cur += ch_len + 1;

    m->result_var = cur;
    if (var_len > 0 && ev->result_var) (void)memcpy(m->result_var, ev->result_var, var_len);
    m->result_var[var_len] = '\0';
    cur += var_len + 1;

    m->source_label = cur;
    if (lab_len > 0 && ev->source_label) (void)memcpy(m->source_label, ev->source_label, lab_len);
    m->source_label[lab_len] = '\0';
    cur += lab_len + 1;

    m->source_line = ev->source_line;
    m->flags = ev->flags;

    /* Allocate choices separately for simpler indexing. */
    m->choices = (struct nem_menu_choice_rec*)nem__alloc(ctx, sizeof(struct nem_menu_choice_rec) * ev->choice_count);
    if (!m->choices) {
        nem__free(ctx, m);
        if (out_err) *out_err = NEM_ERR_OUT_OF_MEMORY;
        return NULL;
    }
    (void)memset(m->choices, 0, sizeof(struct nem_menu_choice_rec) * ev->choice_count);

    m->choice_count = ev->choice_count;

    /* Copy each choice strings (separate allocations). */
    for (i = 0; i < ev->choice_count; i++) {
        nem_err e1;
        nem_err e2;
        nem_err e3;

        cr = &m->choices[i];

        cr->text = nem__strdup_limited(ctx, ev->choices[i].text ? ev->choices[i].text : "", ctx->max_text_bytes, &e1);
        cr->target = nem__strdup_limited(ctx, ev->choices[i].target ? ev->choices[i].target : "", ctx->max_id_bytes, &e2);
        cr->value = nem__strdup_limited(ctx, ev->choices[i].value ? ev->choices[i].value : "", ctx->max_text_bytes, &e3);

        cr->enabled = ev->choices[i].enabled;
        cr->flags = ev->choices[i].flags;

        if (!cr->text || !cr->target || !cr->value || e1 != NEM_OK || e2 != NEM_OK || e3 != NEM_OK) {
            /* cleanup */
            size_t j;
            for (j = 0; j <= i; j++) {
                if (m->choices[j].text) nem__free(ctx, m->choices[j].text);
                if (m->choices[j].target) nem__free(ctx, m->choices[j].target);
                if (m->choices[j].value) nem__free(ctx, m->choices[j].value);
            }
            nem__free(ctx, m->choices);
            nem__free(ctx, m);
            if (out_err) *out_err = NEM_ERR_OUT_OF_MEMORY;
            return NULL;
        }
    }

    if (out_err) *out_err = NEM_OK;
    return m;
}

nem_flow nem_push_menu(nem_ctx* ctx, const nem_menu_event* ev, nem_err* out_err) {
    const char* channel_id;
    nem_channel_policy pol;
    struct nem_menu_rec* m;
    nem_err err;

    if (out_err) *out_err = NEM_OK;

    if (!ctx || !ev || !ev->choices || ev->choice_count == 0) {
        if (out_err) *out_err = NEM_ERR_INVALID_ARGUMENT;
        return NEM_FLOW_CONTINUE;
    }

    if (ctx->state != NEM_STATE_IDLE) {
        if (out_err) *out_err = NEM_ERR_BUSY;
        return NEM_FLOW_WAIT;
    }

    channel_id = ev->channel;
    if (!channel_id || channel_id[0] == '\0') channel_id = "dialogue";

    pol = nem__resolve_policy(ctx, channel_id);

    m = nem__menu_create(ctx, ev, &err);
    if (!m) {
        if (out_err) *out_err = err;
        return NEM_FLOW_CONTINUE;
    }

    /* Present menu */
    if (ctx->p.on_menu_begin) {
        ctx->p.on_menu_begin(ctx->p.user, ev);
    }

    /* Non-blocking menu does not make much sense; treat as blocking anyway. */
    (void)pol;

    ctx->active_menu = m;
    ctx->state = NEM_STATE_MENU_ACTIVE;
    ctx->waiting = NEM_TRUE;

    if (out_err) *out_err = NEM_OK;
    return NEM_FLOW_WAIT;
}

void nem_update(nem_ctx* ctx, nem_time_ms dt_ms) {
    if (!ctx) return;

    /* Latch and clear input each tick. */

    if (ctx->state == NEM_STATE_SAY_ACTIVE) {
        nem_bool revealed;

        revealed = NEM_TRUE;
        if (ctx->p.is_say_revealed) {
            revealed = ctx->p.is_say_revealed(ctx->p.user);
        }

        /* Advance pressed */
        if (ctx->input_advance) {
            if (!revealed) {
                if (ctx->p.reveal_all) {
                    ctx->p.reveal_all(ctx->p.user);
                }
            } else {
                /* Dismiss */
                nem__end_active_say(ctx);
            }
        }

        /* Auto-advance after reveal */
        if (ctx->state == NEM_STATE_SAY_ACTIVE) {
            if (revealed) {
                if (!ctx->active_revealed) {
                    ctx->active_revealed = NEM_TRUE;
                    ctx->active_elapsed_ms = 0;
                } else {
                    /* accumulate */
                    if (ctx->active_hold_ms > 0) {
                        if (dt_ms > 0) {
                            /* clamp addition to avoid overflow */
                            nem_time_ms add;
                            add = dt_ms;
                            if (add > 600000UL) add = 600000UL;
                            ctx->active_elapsed_ms += add;
                        }
                        if (ctx->active_elapsed_ms >= ctx->active_hold_ms) {
                            nem__end_active_say(ctx);
                        }
                    }
                }
            }
        }
    }

    /* Menu does not auto-resolve. */

    /* Clear input latches */
    ctx->input_advance = NEM_FALSE;
}

void nem_input_advance(nem_ctx* ctx) {
    if (!ctx) return;
    ctx->input_advance = NEM_TRUE;
}

void nem_input_skip(nem_ctx* ctx, nem_bool enable) {
    if (!ctx) return;
    ctx->skip_mode = enable ? NEM_TRUE : NEM_FALSE;
}

void nem_menu_select(nem_ctx* ctx, size_t choice_index) {
    nem_action a;
    struct nem_menu_choice_rec* c;

    if (!ctx) return;
    if (ctx->state != NEM_STATE_MENU_ACTIVE) return;
    if (!ctx->active_menu) return;
    if (choice_index >= ctx->active_menu->choice_count) return;

    c = &ctx->active_menu->choices[choice_index];
    if (!c->enabled) return;

    /* Optional result var -> SET */
    if (ctx->active_menu->result_var && ctx->active_menu->result_var[0] != '\0') {
        a.type = NEM_ACTION_SET;
        a.a = ctx->active_menu->result_var;
        if (c->value && c->value[0] != '\0') {
            a.b = c->value;
        } else {
            a.b = c->text;
        }
        a.u = (nem_u32)choice_index;
        (void)nem__actions_push(ctx, &a);
    }

    /* Default behavior: JUMP to target if provided */
    if (c->target && c->target[0] != '\0') {
        a.type = NEM_ACTION_JUMP;
        a.a = c->target;
        a.b = NULL;
        a.u = (nem_u32)choice_index;
        (void)nem__actions_push(ctx, &a);
    }

    nem__end_active_menu(ctx);
}

nem_state nem_get_state(const nem_ctx* ctx) {
    if (!ctx) return NEM_STATE_IDLE;
    return ctx->state;
}

nem_bool nem_is_waiting(const nem_ctx* ctx) {
    if (!ctx) return NEM_FALSE;
    return ctx->waiting;
}

size_t nem_backlog_count(const nem_ctx* ctx) {
    if (!ctx) return 0;
    return ctx->backlog_len;
}

nem_err nem_backlog_get(const nem_ctx* ctx, size_t index_from_oldest, nem_backlog_entry* out_entry) {
    size_t idx;
    struct nem_line* line;

    if (!ctx || !out_entry) return NEM_ERR_INVALID_ARGUMENT;
    if (index_from_oldest >= ctx->backlog_len) return NEM_ERR_INVALID_ARGUMENT;
    if (ctx->backlog_cap == 0) return NEM_ERR_STATE;

    idx = (ctx->backlog_head + index_from_oldest) % ctx->backlog_cap;
    line = ctx->backlog[idx];
    if (!line) return NEM_ERR_STATE;

    out_entry->seq = line->seq;
    out_entry->channel = line->channel;
    out_entry->who_id = line->who_id;
    out_entry->who_display = line->who_display;
    out_entry->text = line->text;
    out_entry->flags = line->flags;
    out_entry->source_label = line->source_label;
    out_entry->source_line = line->source_line;

    return NEM_OK;
}

void nem_backlog_clear(nem_ctx* ctx) {
    size_t i;
    if (!ctx) return;
    if (!ctx->backlog) return;

    for (i = 0; i < ctx->backlog_cap; i++) {
        if (ctx->backlog[i]) {
            nem__free(ctx, ctx->backlog[i]);
            ctx->backlog[i] = NULL;
        }
    }

    ctx->backlog_len = 0;
    ctx->backlog_head = 0;
}

nem_bool nem_poll_action(nem_ctx* ctx, nem_action* out_action) {
    nem_action a;
    if (!ctx || !out_action) return NEM_FALSE;
    if (ctx->action_len == 0) return NEM_FALSE;

    a = ctx->actions[ctx->action_head];
    ctx->action_head = (ctx->action_head + 1) % ctx->action_cap;
    ctx->action_len--;

    *out_action = a;
    return NEM_TRUE;
}

