#ifndef DROVERB89_H
#define DROVERB89_H
#ifdef __cplusplus
extern "C" {
#endif
#define DRO89_VERSION_MAJOR 0
#define DRO89_VERSION_MINOR 1
#define DRO89_VERSION_PATCH 0
#define DRO89_PROVIDER_ERROR (-1)
#define DRO89_PROVIDER_DECLINE 0
#define DRO89_PROVIDER_HANDLED 1
#define DRO89_MACRO_UNKNOWN 0
#define DRO89_MACRO_SHOW 1
#define DRO89_MACRO_DRAW 2
#ifndef DRO89_MAX_PROVIDERS
#define DRO89_MAX_PROVIDERS 16
#endif
#ifndef DRO89_MAX_ARGS
#define DRO89_MAX_ARGS 16
#endif
typedef struct DRO89_Call_s{int macro_id;const char *macro_name;int argc;const char *argv[DRO89_MAX_ARGS];}DRO89_Call;
typedef int (*dro89_provider_fn)(void *user,const DRO89_Call *call);
typedef struct DRO89_Provider_s{int macro_id;int priority;dro89_provider_fn execute;void *user;unsigned char used;}DRO89_Provider;
typedef struct DroVerb89_s{DRO89_Provider providers[DRO89_MAX_PROVIDERS];unsigned short provider_count;int last_error;}DroVerb89;
void dro89_init(DroVerb89 *ctx);
int dro89_resolve_macro(const char *name);
int dro89_register_provider(DroVerb89 *ctx,const char *macro_name,int priority,dro89_provider_fn fn,void *user);
int dro89_execute(DroVerb89 *ctx,const char *macro_name,int argc,const char **argv);
#ifdef __cplusplus
}
#endif
#endif
