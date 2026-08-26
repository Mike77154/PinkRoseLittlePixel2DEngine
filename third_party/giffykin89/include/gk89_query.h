#ifndef GK89_QUERY_H
#define GK89_QUERY_H

#include "gk89_core.h"

#define GK89_Q_TYPE       0x0001u
#define GK89_Q_FAMILY     0x0002u
#define GK89_Q_LAYER      0x0004u
#define GK89_Q_TAG_ANY    0x0008u
#define GK89_Q_TAG_ALL    0x0010u
#define GK89_Q_FLAG_ANY   0x0020u
#define GK89_Q_FLAG_ALL   0x0040u
#define GK89_Q_EXCLUDE_SELF 0x0080u
#define GK89_Q_ACTIVE     0x0100u
#define GK89_Q_ENABLED    0x0200u

struct gk89_filter {
    unsigned int use;
    int type;
    int family;
    int layer;
    gk89_u32 tags;
    unsigned int flags;
};

typedef struct gk89_filter gk89_filter;

#ifdef __cplusplus
extern "C" {
#endif

void gk89_filter_any(gk89_filter *f);
void gk89_filter_type(gk89_filter *f, int type);
void gk89_filter_family(gk89_filter *f, int family);
void gk89_filter_layer(gk89_filter *f, int layer);
void gk89_filter_tag_any(gk89_filter *f, gk89_u32 tags);
void gk89_filter_tag_all(gk89_filter *f, gk89_u32 tags);
void gk89_filter_flag_any(gk89_filter *f, unsigned int flags);
void gk89_filter_flag_all(gk89_filter *f, unsigned int flags);
void gk89_filter_exclude_self(gk89_filter *f, int enabled);
void gk89_filter_enabled_only(gk89_filter *f, int enabled);

int gk89_filter_match(const gk89_world *w, int self_id, int object_id, const gk89_filter *f);
int gk89_query_hit_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, const gk89_filter *f);
int gk89_query_meet_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, const gk89_filter *f);
int gk89_query_hit_rect(gk89_world *w, int self_id, gk89_rect r, const gk89_filter *f);
int gk89_query_hit_list_at(gk89_world *w, int self_id, gk89_fix x, gk89_fix y, const gk89_filter *f, gk89_result_list *list);
int gk89_query_hit_rect_list(gk89_world *w, int self_id, gk89_rect r, const gk89_filter *f, gk89_result_list *list);

#ifdef __cplusplus
}
#endif

#endif
