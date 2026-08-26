#include "vngn_runtime.h"

static int vngn_default_text(void *user, const char *speaker, const char *text)
{
    VNGN_UNUSED(user);
    if (speaker != NULL && speaker[0] != '\0') {
        printf("[%s] %s\n", speaker, text != NULL ? text : "");
    } else {
        printf("%s\n", text != NULL ? text : "");
    }
    return VNGN_OK;
}

static int vngn_default_narration(void *user, const char *text)
{
    VNGN_UNUSED(user);
    printf("%s\n", text != NULL ? text : "");
    return VNGN_OK;
}

static int vngn_default_scene(void *user, const char *text)
{
    VNGN_UNUSED(user);
    printf("[SCENE] %s\n", text != NULL ? text : "");
    return VNGN_OK;
}

static int vngn_default_visual(void *user, const char *op, const char *text)
{
    VNGN_UNUSED(user);
    printf("[%s] %s\n", op != NULL ? op : "VISUAL", text != NULL ? text : "");
    return VNGN_OK;
}

static int vngn_default_audio(void *user, const char *op, const char *text)
{
    VNGN_UNUSED(user);
    printf("[%s] %s\n", op != NULL ? op : "AUDIO", text != NULL ? text : "");
    return VNGN_OK;
}

static int vngn_default_log(void *user, const char *op, const char *text)
{
    VNGN_UNUSED(user);
    printf("[%s] %s\n", op != NULL ? op : "LOG", text != NULL ? text : "");
    return VNGN_OK;
}

void vngn_runtime_api_init(VngnRuntimeApi *api)
{
    api->user = NULL;
    api->on_text = vngn_default_text;
    api->on_narration = vngn_default_narration;
    api->on_scene = vngn_default_scene;
    api->on_visual = vngn_default_visual;
    api->on_audio = vngn_default_audio;
    api->on_log = vngn_default_log;
}
